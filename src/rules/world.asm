; The player's tables in PAGE_WORLD, mapped at 0x0000: see rules.h and game/pages.h.

        PUBLIC  _map, _object_data, _pad_data, _script, _thing_data, _spawn_data, _tube_shape

        defc    _map         = 0x0000   ; 4096
        defc    _object_data = 0x1000   ; 300
        defc    _pad_data    = 0x1140   ; 19
        defc    _script      = 0x1180   ; 888
        defc    _thing_data  = 0x1500   ; 323
        defc    _spawn_data  = 0x1650   ; 224

; The view's: lines 64 to 191 of columns 28 to 31 of the panel, one bit a pixel
        defc    _tube_shape  = 0x1800   ; 512
