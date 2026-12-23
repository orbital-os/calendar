// SPDX-FileCopyrightText: 2026 Reion Wong <reionwong@gmail.com>
// SPDX-License-Identifier: BSD-3-Clause

#include "calendarstore.h"
#include "reminderservice.h"

#include <base/dbus.h>
#include <base/event_loop.h>
#include <base/i18n.h>
#include <base/locale.h>
#include <base/session_language.h>


int main()
{
    orbital::base::Locale::setProcessLocale();
    orbital::i18n::setDomain("orbital-calendar");
    orbital::base::EventLoop loop;
    orbital::base::dbus::Connection* bus = orbital::base::dbus::Connection::session(&loop);
    if (!bus || !bus->requestName("org.orbital.CalendarReminders"))
        return 0;

    orbital::base::SessionLanguage language(bus);
    CalendarStore store;
    ReminderService service(&store, bus);

    // A wake from suspend checks at once rather than when the timer, which
    // stood still meanwhile, runs out.
    orbital::base::dbus::Match sleep;
    if (orbital::base::dbus::Connection* system = orbital::base::dbus::Connection::system(&loop)) {
        orbital::base::dbus::Proxy login(system, "org.freedesktop.login1", "/org/freedesktop/login1",
                                          "org.freedesktop.login1.Manager");
        sleep = login.onSignal("PrepareForSleep", [&service](const orbital::base::dbus::Message& message) {
            bool sleeping = true;
            if (message.read(sleeping) && !sleeping)
                service.check();
        });
    }
    store.loadAsync();
    return loop.run();
}
