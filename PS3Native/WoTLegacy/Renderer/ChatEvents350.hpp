#pragma once
#include <array>
#include <cstdint>
// Actor-owned monotonically increasing events, consumed once by the chat.
struct ChatEvents350 {
 enum Event {Start,Spotted,Miss,Bounce,Penetration,Damage,Track,Kill,Death,Win,Loss,Random,Count};
 using Counters=std::array<uint32_t,Count>;
};
