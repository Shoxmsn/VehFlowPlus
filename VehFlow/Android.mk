LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)
LOCAL_CPP_EXTENSION := .cpp
LOCAL_MODULE    := VehFlowPlus64
LOCAL_SRC_FILES := main.cpp ifp_bikepush.cpp carpush_ifp.cpp carflip_ifp.cpp mod/logger.cpp mod/config.cpp
LOCAL_CFLAGS += -O2 -DNDEBUG -std=c++17 -DAML64 -fexceptions -Wno-unused-function
LOCAL_C_INCLUDES += $(LOCAL_PATH)
LOCAL_LDLIBS += -llog
include $(BUILD_SHARED_LIBRARY)
