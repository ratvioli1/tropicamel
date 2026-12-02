.section .rodata
#define STRINGIFY_PATH_(name) #name
#define STRINGIFY_PATH(name) STRINGIFY_PATH_(name)
#define ASSET(name) .global asset_##name##_start; .global asset_##name##_end; asset_##name##_start:; .incbin STRINGIFY_PATH(images/name.png); asset_##name##_end:
#include "AssetList.inc"
#undef ASSET
.section .note.GNU-stack,"",@progbits
