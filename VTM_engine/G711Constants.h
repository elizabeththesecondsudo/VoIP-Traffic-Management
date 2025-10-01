#ifndef G711_CONSTANTS_H
#define G711_CONSTANTS_H

#include <stdint.h>

namespace VTM
{
    namespace AudioTranscoding
    {
        namespace G711
        {
            constexpr inline int16_t kSegShift = 4;
            constexpr inline int16_t kQuantMask = 0x0F;
            constexpr inline int16_t kSegMask = 0x70;
            constexpr inline int16_t kSignBit = 0x80;
            constexpr inline int16_t kBias = 0x84;
            constexpr inline int16_t kClip = 8159;
        }
    }
}

#endif // !G711_CONSTANTS_H
