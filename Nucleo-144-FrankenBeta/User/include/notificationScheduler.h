// ---------------------------------------------------------------------------
// notificationScheduler.h
//    
// Description: Allows subscribers to sign up to sign up to receive a 
//    notification at some specified time in the future.  Subscribers may
//    sign up for more than one notification.  Unsubscription cancels all
//    the subscriber's notifications.
//
// Created: 3/22/2016
// ---------------------------------------------------------------------------

#pragma once

#include <stdint.h>

class NotificationSubscriber;

class NotificationScheduler {
public:
  enum NotificationType {
    TIMEOUT,
    CHANGE_CURRENT_LIMIT
  };
  enum Error {
    OK,
    NOTIFICATION_LIST_FULL
  };

  NotificationScheduler();
  ~NotificationScheduler() {};

  Error subscribe(NotificationSubscriber* subscriber, 
                  NotificationType type,
                  uint32_t timeUntilNotification_ms);
  // unsubscribe cancels all the subscriber's notifications
  void unsubscribe(NotificationSubscriber* subscriber);

  // called by a 1ms timer interrupt
  void timerTick_ISR();

private:
  // private struct
  struct Notification {
    NotificationSubscriber* subscriber;
    NotificationType notificationType;
    uint32_t notificationTime_ms;
  };
  // constants
  static const int _kMaxNumNotifications = 10;

  // the notifications
  Notification _notification[_kMaxNumNotifications];

  // state
  bool     _isEmpty;
  uint32_t _time_ms;

  // private member function
  void updateEmptyFlag();
};

class NotificationSubscriber {
public:
  NotificationSubscriber() {};
  ~NotificationSubscriber() {};
  virtual void notification_ISR(NotificationScheduler::NotificationType type) = 0;  // pure virtual
};

