include ../test_defines.mk

TARGET = run_test
SOURCES += $(wildcard ./*.c)
OBJECTS = $(addprefix $(OBJDIR)/,$(notdir $(SOURCES:.c=.o)))

# wrap delete because conflict with amxb_del in test_removal_test
WRAP_FUNC=-Wl,--wrap=
MOCK_WRAP=amxp_timer_new \
          amxp_timer_delete \
          amxp_timer_start \
          amxp_timer_stop \
          amxp_timer_remaining_time \
          amxp_timer_get_state \
          amxp_subproc_new \
          amxp_subproc_delete \
          amxp_subproc_start \
          amxp_subproc_is_running \
          amxp_subproc_wait \
          amxp_subproc_kill \
          amxb_call \
	  amxb_be_who_has \
	  ubus_connect \
          ubus_register_subscriber \
          ubus_subscribe \
          ubus_lookup_id \
          ubus_event_handler \
          ubus_free

LDFLAGS += -g $(addprefix $(WRAP_FUNC),$(MOCK_WRAP))

include ../test_targets.mk
