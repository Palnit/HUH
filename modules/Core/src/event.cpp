#include "HUH/logging.h"

#include <HUH/definitions.h>
#include <HUH/types.h>
#include <atomic>

#include <HUH/event.h>

namespace HUH {

static std::atomic<Uint64> s_next_event_id = 0;

Uint64 EventHandler::GetNextEventId() {
    ++s_next_event_id;

    if (s_next_event_id == 0) {
        ++s_next_event_id;
    }

    return s_next_event_id;
}

}// namespace HUH