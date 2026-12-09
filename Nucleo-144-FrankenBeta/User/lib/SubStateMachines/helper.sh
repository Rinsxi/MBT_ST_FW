#!/bin/zsh

for i in ST_RESET ST_STANDBY ST_INITIALIZE ST_OFFLINE ST_READY ST_PREHEAT ST_ROAST ST_COOL ST_SHUTDOWN ST_ERROR; do \

touch $i\_StateMachine.cpp $i\_StateMachine.h ;\

done
