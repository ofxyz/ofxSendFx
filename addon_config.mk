meta:
	ADDON_NAME = ofxSendFx
	ADDON_DESCRIPTION = Plug-and-play send/return FX bus for openFrameworks
	ADDON_AUTHOR = ofxKitty
	ADDON_TAGS = "audio" "fx" "send"
	ADDON_URL = https://github.com/ofxyz/ofxSendFx

common:
	ADDON_INCLUDES = src
	ADDON_INCLUDES += src/adapters
	ADDON_INCLUDES += ../ofxAcidBox/libs/acidbox
	ADDON_SOURCES_EXCLUDE = adapters/FxObject.cpp
	ADDON_SOURCES_EXCLUDE += adapters/FxObject.h
	ADDON_DEFINES = OFX_SENDFX_AVAILABLE

msys2:
	ADDON_INCLUDES += ../ofxAudioFile/src
	ADDON_INCLUDES += ../ofxAudioFile/libs
