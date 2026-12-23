// Nunito (SIL Open Font License 1.1, fonts/LICENSE-Nunito.txt) in the four weights the kit draws with, inside the program so
// that it looks the same on every system. The bytes are arrays the build writes from fonts/ (cmake/embed.cmake): #embed and
// .incbin are not in every compiler a recomp is built with.
#include "kit_text.h"

extern const unsigned char nunito_regular[], nunito_semibold[], nunito_bold[], nunito_extrabold[];
extern const size_t nunito_regular_size, nunito_semibold_size, nunito_bold_size, nunito_extrabold_size;

namespace kit {

FontData EmbeddedNunito(Weight weight) {
    switch (weight) {
    case Weight::Regular: return {nunito_regular, nunito_regular_size};
    case Weight::SemiBold: return {nunito_semibold, nunito_semibold_size};
    case Weight::Bold: return {nunito_bold, nunito_bold_size};
    default: return {nunito_extrabold, nunito_extrabold_size};
    }
}

} // namespace kit
