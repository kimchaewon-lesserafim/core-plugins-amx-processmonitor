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
#include "processmonitor.h"
#include "dm_processmonitor.h"

void pm_update_process_monitoring_params(test_t* test, amxd_trans_t* trans) {
    int32_t process_fail_num = 0;
    int32_t process_respawn_num = 0;

    when_null(test, exit);

    process_fail_num = amxd_object_get_value(int32_t, test->object, "NumProcessFail", NULL);
    process_respawn_num = amxd_object_get_value(int32_t, test->object, "NumProcessRespawn", NULL);

    if(!test->process_monitor_enabled ) {
            process_fail_num = -1;
            process_respawn_num = -1;
    }
    else {
       process_fail_num=(process_fail_num != -1)?process_fail_num:0;
       process_respawn_num=(process_respawn_num != -1)?process_respawn_num:0;
    }

    amxd_trans_set_value(int32_t, trans, "NumProcessFail", process_fail_num);
    amxd_trans_set_value(int32_t, trans, "NumProcessRespawn", process_respawn_num);

    pm_test_update_process_respawn_params(test);

exit:
    return;
}

static void pm_handle_process_service_stop_event(test_t* test) {
    amxd_trans_t transaction;
    amxd_status_t status = amxd_status_ok;

    amxd_trans_init(&transaction);
    amxd_trans_select_object(&transaction, test->object);
    amxd_trans_set_attr(&transaction, amxd_tattr_change_ro, true);

    // For service.stop event, Mark Fail Reason as 'Process Stopped'
    SAH_TRACEZ_WARNING(ME, "For service.stop event, Mark Fail Reason as 'Process Stopped'");
    amxd_trans_set_value(cstring_t, &transaction, "LastFailReason", PM_TEST_FAIL_REASON_TEST_PROCESS_STOPPED);

    status = amxd_trans_apply(&transaction, get_dm());
    when_false_trace(status == amxd_status_ok, exit, ERROR, "Failed to map service event: 'service.stop' updates with AMX DataModel for service:%s with error %d", test->name, status);

    SAH_TRACEZ_WARNING(ME, "Mapping service event: 'service.stop' with Amx ProcessMonitor DataModel done successfully for service: %s", test->name);

exit:
    amxd_trans_clean(&transaction);
    return;
}

static void pm_handle_process_instance_fail_event(test_t* test) {
    // For instance.fail event, Mark Fail Reason as 'Process Failed' and call pm_handle_result->pm_Mark health as bad, Increment fail Nums
    SAH_TRACEZ_WARNING(ME, "For instance.fail event, Mark the Fail Reason as 'Process Failed' and Mark result as fail, call pm_handle_result->pm_handle_test_update_ko");

    amxd_trans_t transaction;
    amxd_status_t status = amxd_status_ok;

    amxd_trans_init(&transaction);
    amxd_trans_select_object(&transaction, test->object);
    amxd_trans_set_attr(&transaction, amxd_tattr_change_ro, true);

    amxd_trans_set_value(cstring_t, &transaction, "LastFailReason", PM_TEST_FAIL_REASON_TEST_PROCESS_FAILED);
    amxd_trans_set_value(int32_t, &transaction, "NumProcessFail", amxd_object_get_value(int32_t, test->object, "NumProcessFail", NULL) + 1);

    status = amxd_trans_apply(&transaction, get_dm());
    when_false_trace(status == amxd_status_ok, exit, ERROR, "Failed to map service event: 'instance.fail' updates with AMX DataModel for service:%s with error %d", test->name, status);

    SAH_TRACEZ_INFO(ME, "Process test '%s' seems to be NOK", test->name);

    if(!test->active) {
        test->active = true;
        test->fail_action_executed = false;
        test->only_check_positive = false;
        test->has_result = true;
        test->result = false;
        pm_handle_result(test);
    }

    SAH_TRACEZ_WARNING(ME, "Mapping service event: 'instance.fail' with Amx ProcessMonitor DataModel done successfully for service: %s", test->name);

exit:
    amxd_trans_clean(&transaction);
    return;

}

static void pm_handle_process_instance_stop_event(test_t* test) {
    // For instance.stop event, Mark result as fail and call pm_handle_result->pm_handle_test_update_ko, Mark Fail Reason as Process Instance Stopped
    SAH_TRACEZ_WARNING(ME, "For instance.stop event, Mark result as fail and call pm_handle_result->pm_handle_test_update_ko, Mark Fail Reason as Process Instance Stopped");
    amxd_trans_t transaction;
    amxd_status_t status = amxd_status_ok;

    amxd_trans_init(&transaction);
    amxd_trans_select_object(&transaction, test->object);
    amxd_trans_set_attr(&transaction, amxd_tattr_change_ro, true);

    amxd_trans_set_value(cstring_t, &transaction, "LastFailReason", PM_TEST_FAIL_REASON_TEST_PROCESS_INSTANCE_STOPPED);
    amxd_trans_set_value(int32_t, &transaction, "NumProcessFail", amxd_object_get_value(int32_t, test->object, "NumProcessFail", NULL) + 1);

    status = amxd_trans_apply(&transaction, get_dm());
    when_false_trace(status == amxd_status_ok, exit, ERROR, "Failed to map service event: 'instance.stop' updates with AMX DataModel for service:%s with error %d", test->name, status);

    SAH_TRACEZ_INFO(ME, "Process test '%s' seems to be NOK", test->name);

    if(!test->active) {
        test->active = true;
        test->fail_action_executed = false;
        test->only_check_positive = false;
        test->has_result = true;
        test->result = false;
        pm_handle_result(test);
    }

    SAH_TRACEZ_WARNING(ME, "Mapping service event: 'instance.stop' with Amx ProcessMonitor DataModel done successfully for service: %s", test->name);

exit:
    amxd_trans_clean(&transaction);
    return;
}

static void pm_handle_process_service_start_event(test_t* test) {
    amxd_trans_t transaction;
    amxd_status_t status = amxd_status_ok;

    amxd_trans_init(&transaction);
    amxd_trans_select_object(&transaction, test->object);
    amxd_trans_set_attr(&transaction, amxd_tattr_change_ro, true);

    // For service.start event, Reset the respawn counter
    SAH_TRACEZ_WARNING(ME, "For service.start event, Reset the respawn counter");
    amxd_trans_set_value(int32_t, &transaction, "NumProcessRespawn", 0);

    status = amxd_trans_apply(&transaction, get_dm());
    when_false_trace(status == amxd_status_ok, exit, ERROR, "Failed to map service event: 'service.start' updates with AMX DataModel for service:%s with error %d", test->name, status);

    SAH_TRACEZ_WARNING(ME, "Mapping service event: 'service.start' with Amx ProcessMonitor DataModel done successfully for service: %s", test->name);

exit:
    amxd_trans_clean(&transaction);
    return;
}


static void pm_handle_process_instance_respawn_event(test_t* test) {
    amxd_trans_t transaction;
    amxd_status_t status = amxd_status_ok;

    amxd_trans_init(&transaction);
    amxd_trans_select_object(&transaction, test->object);
    amxd_trans_set_attr(&transaction, amxd_tattr_change_ro, true);

    // For instance.respawn event, Increment the respawn counter
    SAH_TRACEZ_WARNING(ME, "For respawn event, Increment the respawn counter");
    amxd_trans_set_value(int32_t, &transaction, "NumProcessRespawn", amxd_object_get_value(int32_t, test->object, "NumProcessRespawn", NULL)+1);

    status = amxd_trans_apply(&transaction, get_dm());
    when_false_trace(status == amxd_status_ok, exit, ERROR, "Failed to map service event: 'instance.respawn' updates with AMX DataModel for service:%s with error %d", test->name, status);

    SAH_TRACEZ_WARNING(ME, "Mapping service event: 'instance.respawn' with Amx ProcessMonitor DataModel done successfully for service: %s", test->name);

exit:
    amxd_trans_clean(&transaction);
    return;
}

void pm_handle_process_event(test_t* test, const char* method) {
    when_null_trace(test, exit, WARNING, "Test is NULL");

    if(!strcmp(method, "service.start")) {
       pm_handle_process_service_start_event(test);
    }
    else if(!strcmp(method, "instance.start")) {
       pm_test_update_process_respawn_params(test);
    }
    else if(!strcmp(method, "instance.respawn")) {
       pm_handle_process_instance_respawn_event(test);
    }
    else if(!strcmp(method, "instance.stop")) {
       pm_handle_process_instance_stop_event(test);
    }
    else if(!strcmp(method, "instance.fail")) {
       pm_handle_process_instance_fail_event(test);
    }
    else if(!strcmp(method, "service.stop")) {
       pm_handle_process_service_stop_event(test);
    }

exit:
    return;
}
