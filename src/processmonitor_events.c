/****************************************************************************
**
** SPDX-License-Identifier: BSD-2-Clause-Patent
**
** SPDX-FileCopyrightText: Copyright (c) 2023 SoftAtHome
**
** Redistribution and use in source and binary forms, with or without modification,
** are permitted provided that the following conditions are met:
**
** 1. Redistributions of source code must retain the above copyright notice,
** this list of conditions and the following disclaimer.
**
** 2. Redistributions in binary form must reproduce the above copyright notice,
** this list of conditions and the following disclaimer in the documentation
** and/or other materials provided with the distribution.
**
** Subject to the terms and conditions of this license, each copyright holder
** and contributor hereby grants to those receiving rights under this license
** a perpetual, worldwide, non-exclusive, no-charge, royalty-free, irrevocable
** (except for failure to satisfy the conditions of this license) patent license
** to make, have made, use, offer to sell, sell, import, and otherwise transfer
** this software, where such license applies only to those patent claims, already
** acquired or hereafter acquired, licensable by such copyright holder or contributor
** that are necessarily infringed by:
**
** (a) their Contribution(s) (the licensed copyrights of copyright holders and
** non-copyrightable additions of contributors, in source or binary form) alone;
** or
**
** (b) combination of their Contribution(s) with the work of authorship to which
** such Contribution(s) was added by such copyright holder or contributor, if,
** at the time the Contribution is added, such addition causes such combination
** to be necessarily infringed. The patent license shall not apply to any other
** combinations which include the Contribution.
**
** Except as expressly stated above, no rights or licenses from any copyright
** holder or contributor is granted under this license, whether expressly, by
** implication, estoppel or otherwise.
**
** DISCLAIMER
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
** AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
** IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
** ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDERS OR CONTRIBUTORS BE
** LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
** DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
** SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
** CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
** OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE
** USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
**
****************************************************************************/
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

#include "processmonitor.h"
#include "dm_processmonitor.h"
#include <yajl/yajl_gen.h>
#include <amxj/amxj_variant.h>

enum {
    MSG_SERVICE,
    MSG_INSTANCE,
    __MSG_MAX
};

static const struct blobmsg_policy service_event_policy[__MSG_MAX] = {
        [MSG_SERVICE] = { .name = "service", .type = BLOBMSG_TYPE_STRING },
        [MSG_INSTANCE]= { .name = "instance",.type = BLOBMSG_TYPE_STRING },
};

// Function to export service event data in file
static void log_dump_service_event(test_t* test, int test_idx, const char* method, amxc_var_t* pm_test_data) {
    amxc_string_t templ_str;
    amxc_string_t data;
    amxc_var_t res;
    const char* buffer = NULL;
    int file = -1;
    int rv = -1;
    variant_json_t* writer = NULL;
    processmonitor_bus_ctx_t* pm_bus_ctx = pm_get_process_monitor_bus_ctx();

    amxc_string_init(&templ_str, 0);
    amxc_string_setf(&templ_str, "ProcessMonitor.Test.%d.", test_idx);
    
    amxc_string_init(&data, 0);

    if(pm_test_data == NULL) {
      rv = amxb_get(pm_bus_ctx->bus_ctx, amxc_string_get(&templ_str, 0), 0, &res, 5);
      when_failed_trace(rv, exit, ERROR, "Failed to get 'ProcessMonitor.Test.%d.' dm from bus: %d", test_idx, rv);
      pm_test_data = amxc_var_get_first(&res);
    }

    file = open(PM_SERVICE_EVENT_LOG_DUMP_FILE_PATH, O_WRONLY | O_CREAT | O_APPEND, 0644);
    when_true_trace(file < 0, exit, ERROR, "Unable to create/open service event dump file %s", PM_SERVICE_EVENT_LOG_DUMP_FILE_PATH);

    amxc_string_setf(&data, "Received UBUS Notification on service: %s Event for the prpl service:%s.., Dumping the DataModel - ProcessMonitor.Test.%d for reference", method, test->name, test_idx);
    buffer = amxc_string_get(&data, 0);
    SAH_TRACEZ_WARNING(ME, "%s", buffer);

    rv=write(file, buffer, strlen(buffer));
    when_true_trace(rv==-1, exit, ERROR, "Unable to write service event on dump file: %s", PM_SERVICE_EVENT_LOG_DUMP_FILE_PATH);

    amxj_writer_new(&writer, pm_test_data);
    rv = amxj_write(writer, file);
    when_true_trace(rv <= 0, exit, ERROR, "Amx Json write call fails with error: %d", rv);

exit:
    if(writer != NULL) {
	amxj_writer_delete(&writer);
    }
    if(file != -1) {
        close(file);
    }
    amxc_string_clean(&templ_str);
    amxc_string_clean(&data);
    return;
}

static int process_events_subscribe_cb(UNUSED struct ubus_context *ctx,
                         UNUSED struct ubus_object *obj,
                         UNUSED struct ubus_request_data *req, const char *method,
                         struct blob_attr *msg) {

    struct blob_attr *service_event_attr[__MSG_MAX];
    char* service_name = NULL;
    test_t* current_test = NULL;
    int current_test_idx;

    // Parse the blob_attr using the policy
    blobmsg_parse(service_event_policy, __MSG_MAX, service_event_attr, blob_data(msg), blob_len(msg));

    if(service_event_attr[MSG_SERVICE]) {
            service_name = blobmsg_get_string(service_event_attr[MSG_SERVICE]);
    }

    processmonitor_t* pm = pm_get_process_monitor();
    amxc_llist_it_t* test = amxc_llist_get_first(&(pm->tests));
    for (current_test_idx=1; test != NULL;test=amxc_llist_it_get_next(test),current_test_idx++) {
	    current_test = ((test_t*) amxc_container_of(test, test_t, it));
	    if(!strcmp(current_test->name, service_name)) {
		    break;
	    }
    }
    when_null_trace(current_test, exit, ERROR, "Failed to fetch test object for service: %s from amxc container as its test may not configured with Amx Process Monitor", service_name);
    when_false_trace(current_test->process_monitor_enabled, exit, WARNING, "Process Monitoring not enabled for service: %s, Hence skipping the process service event handler & its statistics", service_name);
    when_true_trace(pm->reboot_stage > PM_REBOOT_STAGE_NONE, exit, WARNING, "Currently system in reboot mode, Hence skipping the process service event handler & its statistics for service:%s", service_name);
    SAH_TRACEZ_WARNING(ME,"Prpl Process/Plugin: %s , Received Process Service Event: %s - Hence calling its handler: pm_handle_service_%s_event() for recording statistics/handling Hung detection", current_test->name, method, method);
    pm_handle_process_event(current_test, method);

exit:
    if(current_test && current_test->log_entry_enabled && (!strcmp(method, "instance.fail") || !strcmp(method, "instance.respawn"))) 
    {
	log_dump_service_event(current_test, current_test_idx, method, NULL);
    }
    return 0;
}

void mock_pm_ubus_subscribe_cb(char* method, struct blob_attr *msg, UNUSED amxc_var_t* pm_var_data, test_t* cur_test, int test_idx) {
      process_events_subscribe_cb(NULL, NULL, NULL, method, msg);
      log_dump_service_event(cur_test, test_idx, method, pm_var_data);
}

static void pm_ubus_event_handler(UNUSED int fd, void* priv) {
    // Handle ubus events here
    struct ubus_context *ubus_ctx = (struct ubus_context*)priv;
    ubus_handle_event(ubus_ctx); // or similar ubus API
}

int pm_ubus_subscribe_call(processmonitor_bus_ctx_t *pm_bus_ctx) {

   int ret = -1;

   // Initialize ubus & amx bus context
   pm_bus_ctx->ubus_ctx = ubus_connect(NULL);
   when_null_trace(pm_bus_ctx->ubus_ctx, exit, ERROR, "Failed to create ubus ctx for process/service events subscribe call");

   pm_bus_ctx->bus_ctx = amxb_be_who_has("service");
   when_null_trace(pm_bus_ctx->bus_ctx, exit, ERROR, "Failed to get amx bus ctx for process/service ubus events");

   // Initialize subscriber callback
   pm_bus_ctx->subscriber.cb = process_events_subscribe_cb;

   // Register subscriber object (required before subscribing)
   ret = ubus_register_subscriber(pm_bus_ctx->ubus_ctx, &pm_bus_ctx->subscriber);
   when_failed_trace(ret, exit, ERROR, "Failed to register for ubus subscription, exit error: %i", ret);

   // Lookup the object you want to subscribe to
   ret = ubus_lookup_id(pm_bus_ctx->ubus_ctx, PM_SERVICE_UBUS_OBJ, &pm_bus_ctx->subscribe_req_id);
   when_failed_trace(ret, exit, ERROR, "Failed to fetch the ubus object: %s, exit error: %i", PM_SERVICE_UBUS_OBJ, ret);

   // Subscribe to the object
   ret = ubus_subscribe(pm_bus_ctx->ubus_ctx, &pm_bus_ctx->subscriber, pm_bus_ctx->subscribe_req_id);
   when_failed_trace(ret, exit, ERROR, "Failed to subscribe for the ubus object: %s notifications, exit error: %i", PM_SERVICE_UBUS_OBJ, ret);

   //Mark Ubus subscription as succeeds to take care of its cleanup during exit
   pm_bus_ctx->ubus_subscribed = true;

   //Add ubus context with Ambiorix loop to handle its subscribed events
   ret = amxp_connection_add(pm_bus_ctx->ubus_ctx->sock.fd, pm_ubus_event_handler, NULL, AMXP_CONNECTION_CUSTOM, pm_bus_ctx->ubus_ctx);
   when_failed_trace(ret, exit, ERROR, "Failed to add ubus subscribe handler with AMXP connection loop for the ubus object: %s, exit error: %i", PM_SERVICE_UBUS_OBJ, ret);

exit:
   if(ret != 0) {
     if(pm_bus_ctx->ubus_subscribed) {
       ubus_unsubscribe(pm_bus_ctx->ubus_ctx, &pm_bus_ctx->subscriber, pm_bus_ctx->subscribe_req_id);
       pm_bus_ctx->ubus_subscribed = false;
     }
     if(pm_bus_ctx->ubus_ctx != NULL) {
       ubus_free(pm_bus_ctx->ubus_ctx);
       pm_bus_ctx->ubus_ctx = NULL;
     }
   }
   return ret;
}
