# You can add more sources here and libraries if needed
SRCS += $(APP_SRCS_PATH)bme68x/bme68x.c
INCLUDES += -I$(APP_SRCS_PATH)bme68x
LIBS +=
LDFLAGS +=
LDLIBS +=

CFLAGS += -DBME68X_DO_NOT_USE_FPU


# Example:
# SRCS += $(APP_SRCS_PATH)my_driver.c
# LIBS += my_lib.a
# include math.h lib
# LDLIBS += -lm

# Use Shared Data
SHARED_DATA=yes

APP_PRINTING=yes

# Use App Scheduler and configure it
APP_SCHEDULER=yes
APP_SCHEDULER_TASKS=4
