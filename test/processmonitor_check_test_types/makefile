include ../test_defines.mk

TARGET = run_test
SOURCES += $(wildcard ./*.c)
OBJECTS = $(addprefix $(OBJDIR)/,$(notdir $(SOURCES:.c=.o)))

WRAP_FUNC=-Wl,--wrap=
MOCK_WRAP=amxp_subproc_start \
          amxb_call \
	  amxb_be_who_has \
	  amxp_connection_add \
          pm_validate_test \
          pm_perform_test \
          pm_initialize_test \
          stat \
	  ubus_connect \
	  ubus_register_subscriber \
	  ubus_subscribe \
	  ubus_lookup_id \
	  ubus_free \
	  time \
	  amxc_ts_now \
          system

LDFLAGS += -g $(addprefix $(WRAP_FUNC),$(MOCK_WRAP))

include ../test_targets.mk
