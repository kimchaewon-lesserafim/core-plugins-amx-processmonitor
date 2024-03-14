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

#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <stdio.h>

#include "processmonitor.h"

static bool pm_custom_stop(test_t* test);

static void pm_custom_test_event_handler(UNUSED const char* const sig_name,
                                         const amxc_var_t* const data,
                                         void* priv) {

    test_t* test = priv;
    uint32_t exit_code = -1;

    amxp_timer_stop(test->timer_check);
    test->has_result = true;
    exit_code = GET_UINT32(data, "ExitCode");
    if(exit_code != EXIT_SUCCESS) {
        SAH_TRACEZ_WARNING(ME, "Custom test '%s' failed verification", test->name);
        test->result = false;
    } else {
        SAH_TRACEZ_INFO(ME, "Custom test '%s' verified to be OK", test->name);
        test->result = true;
    }
    pm_handle_result(test);
}

static bool pm_custom_provide(test_t* test) {
    SAH_TRACEZ_INFO(ME, "Providing environment for custom test '%s'", test->name);

    if(test->process != NULL) {
        SAH_TRACEZ_ERROR(ME, "Programming error - providing custom test while something is already provided");
        return false;
    }

    if(amxp_subproc_new(&(test->process)) != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to create process for custom test '%s'", test->name);
        return false;
    }

    amxp_slot_connect(amxp_subproc_get_sigmngr(test->process), "stop", NULL, pm_custom_test_event_handler, test);

    return true;
}

static void pm_custom_release(test_t* test) {
    SAH_TRACEZ_INFO(ME, "Releasing environment for custom test '%s'", test->name);

    pm_custom_stop(test);

    amxp_subproc_delete(&(test->process));
}

static bool pm_custom_perform(test_t* test) {
    char cmd[255];
    SAH_TRACEZ_INFO(ME, "Perform custom test '%s'", test->name);

    if((test->process == NULL) || amxp_subproc_is_running(test->process)) {
        SAH_TRACEZ_ERROR(ME, "Environment is not ok to perform test");
        return false;
    }

    /* Always set exit handler first, it might have been cleared previously */
    amxp_slot_connect(amxp_subproc_get_sigmngr(test->process), "stop", NULL, pm_custom_test_event_handler, test);

    snprintf(cmd, 255, "%s%s test", SCRIPT_DIR, test->name);
    SAH_TRACEZ_INFO(ME, "test '%s'", cmd);
    if(amxp_subproc_start(test->process, (char*) "/bin/sh", "-c", cmd, NULL) != 0) {
        SAH_TRACEZ_WARNING(ME, "Failed to start process for custom test '%s'", test->name);
        return false;
    }

    amxp_timer_start(test->timer_check, amxd_object_get_value(uint32_t, test->pm->object, "TestCustomTimeout", NULL));

    return true;
}

static bool pm_custom_stop(test_t* test) {
    SAH_TRACEZ_NOTICE(ME, "Stop verification of custom test '%s'", test->name);

    if((test->process != NULL) && amxp_subproc_is_running(test->process)) {
        amxp_timer_stop(test->timer_check);
        amxp_slot_connect(amxp_subproc_get_sigmngr(test->process), "stop", NULL, NULL, NULL);
        amxp_subproc_kill(test->process, SIGKILL);
    }

    return true;
}

static void pm_custom_timed_out(test_t* test) {
    SAH_TRACEZ_WARNING(ME, "Custom test '%s' timed out on verification", test->name);

    amxp_slot_connect(amxp_subproc_get_sigmngr(test->process), "stop", NULL, NULL, NULL);
    amxp_subproc_kill(test->process, SIGKILL);

    test->has_result = true;
    test->result = false;

    pm_handle_result(test);
}

static test_functions_t custom_funcs =
{
    .provide = pm_custom_provide,
    .release = pm_custom_release,
    .perform = pm_custom_perform,
    .stop = pm_custom_stop,
    .timed_out = pm_custom_timed_out,
};

void pm_set_custom_functions(test_t* test) {
    test->funcs = &custom_funcs;
}
