#ifndef EVENTMANAGER_H
#define EVENTMANAGER_H

#include "Menus.h"

class EventManager : public Menus {
public:
    EventManager() {
        initSampleData();
        loadedAtStart = tryLoadFiles();
    }

    ~EventManager() {
        deleteAllEvents();
    }

    EventManager(const EventManager&) = delete;
    EventManager& operator=(const EventManager&) = delete;

    void run() {
        try {
            if (loadedAtStart) {
                std::cout << cyan("\n  Saved data from your last session was loaded.\n");
            }
            mainMenuLoop();
            std::cout << green("  Goodbye! Thank you for using EventPro.\n");
        } catch (const InputClosedException&) {
            std::cout << "\n" << yellow("  Input closed. Exiting EventPro.\n");
        }
    }
};

#endif
