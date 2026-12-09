// ---------------------------------------------------------------------------
// notificationScheduler.cpp
//
// Created: 3/22/2016
// ---------------------------------------------------------------------------

#include "notificationScheduler.h"
#include <stdio.h>   // for NULL


NotificationScheduler::NotificationScheduler()
  : _isEmpty(true),
    _time_ms(0) {
  // start with an empty list
  for (int i = 0; i < _kMaxNumNotifications; i++) {
    _notification[i].subscriber = NULL;
    _notification[i].notificationType = TIMEOUT;
    _notification[i].notificationTime_ms = 0;
  }
}

NotificationScheduler::Error NotificationScheduler::subscribe(
                                        NotificationSubscriber* subscriber, 
                                        NotificationType type,
                                        uint32_t timeUntilNotification_ms) {
  // find first available slot
  for (int i = 0; i < _kMaxNumNotifications; i++) {
    if (_notification[i].subscriber == NULL) {
      _notification[i].subscriber = subscriber;
      _notification[i].notificationType = type;
      _notification[i].notificationTime_ms = _time_ms + 
                                             timeUntilNotification_ms;
      _isEmpty = false;
      return OK;
    }
  }
  // error if no empty slot found
  return NOTIFICATION_LIST_FULL;
}

void NotificationScheduler::unsubscribe(NotificationSubscriber* subscriber) {
  // delete all the subscriber's notifications
  for (int i = 0; i < _kMaxNumNotifications; i++) {
    if (_notification[i].subscriber == subscriber) {
      _notification[i].subscriber = NULL;
    }
  }
  updateEmptyFlag();
}

// called by a 1ms timer interrupt
void NotificationScheduler::timerTick_ISR() {
  // the _isEmpty flag is used here to save time; no point indexing through
  //   the list of notifications if it's empty
  if (_isEmpty) {
    return;
  }
  // check if notification time has been reached for any of the notifications;
  //   if yes, delete the notification and alert the subscriber
  // a priority queue would be a more efficient way to implement this than 
  //   an array -- note for future developer with some time to do it
  for (int i = 0; i < _kMaxNumNotifications; i++) {
    Notification nt = _notification[i];
    if (nt.subscriber && (nt.notificationTime_ms == _time_ms)) {
      NotificationSubscriber* s = nt.subscriber;
      nt.subscriber = NULL;
      updateEmptyFlag();
      s->notification_ISR(nt.notificationType);
    }
  }
  _time_ms++;
}

//
// private
//

void NotificationScheduler::updateEmptyFlag() {
  for (int i = 0; i < _kMaxNumNotifications; i++) {
    if (_notification[i].subscriber) {
      _isEmpty = false;
      return;
    }
  }
  _isEmpty = true;
  return;
}