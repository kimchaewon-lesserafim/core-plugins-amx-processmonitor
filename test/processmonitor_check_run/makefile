include ../test_defines.mk

TARGET = run_test
SOURCES += $(wildcard ./*.c)
OBJECTS = $(addprefix $(OBJDIR)/,$(notdir $(SOURCES:.c=.o)))

WRAP_FUNC=-Wl,--wrap=
MOCK_WRAP=amxp_subproc_new \
          amxp_subproc_delete \
          amxp_subproc_start \
          amxp_subproc_is_running \
          amxp_subproc_wait \
          amxp_subproc_kill \
          amxp_connection_add \
          amxb_call \
          amxb_be_who_has \
          pm_validate_test \
          pm_perform_test \
          pm_initialize_test \
          time \
          ubus_connect \
          ubus_register_subscriber \
          ubus_subscribe \
          ubus_lookup_id \
          ubus_free \
          amxc_ts_now

LDFLAGS += -g $(addprefix $(WRAP_FUNC),$(MOCK_WRAP))

include ../test_targets.mk
