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
          amxb_call \
          pm_validate_test \
          pm_perform_test \
          pm_initialize_test \
          time \
          amxc_ts_now

LDFLAGS += -g $(addprefix $(WRAP_FUNC),$(MOCK_WRAP))

include ../test_targets.mk
