#pragma once
// The PSP arp effect, built in. Its source is used as it is; the namespace keeps its classes
// apart from ArpShot Fx's own, so everything it includes is loaded first.
#include <juce_audio_utils/juce_audio_utils.h>
#include <BinaryData.h>
#include <array>
#include <atomic>
#include <deque>
#include <limits>
#include <set>
#define ARP_EFFECT 1
namespace psp {
#include "PSP/Plugin.cpp"
}
