#include <cpctelera.h>

// Custom lightweight unsigned integer to string (no stdio.h sprintf)
void uint16_to_str(u16 value, u8* buffer) {
    u8 i;
    for (i = 5; i > 0; i--) {
        buffer[i - 1] = '0' + (value % 10);
        value /= 10;
    }
    buffer[5] = '\0'; // Null terminator
}

// Custom helper to convert u8 to binary string
void u8_to_bin_str(u8 value, u8* buffer, u8 len) {
    u8 i;
    for (i = 0; i < len; i++) {
        buffer[len - 1 - i] = (value & (1 << i)) ? '1' : '0';
    }
    buffer[len] = '\0';
}

void main(void) {
    u16 paddle_pos, high, low, temp;
    u8  fire2, row9, row6, bits;
    u16 min_v = 0xFFFF, max_v = 0;
    u8  str_buf[10];
    
    cpct_disableFirmware();
    cpct_setVideoMode(2);
    cpct_clearScreen(0); 

    cpct_drawStringM2("CPC PADDLE TEST", cpct_getScreenPtr((void*)0xC000, 0, 0), 1);
    
    while (1) {
        cpct_waitVSYNC();
        cpct_scanKeyboard_f();
        
        // Pressed keys are 0 (active LOW), so we invert them to be 1 (active HIGH)
        row9 = ~cpct_keyboardStatusBuffer[9];
        row6 = ~cpct_keyboardStatusBuffer[6];
        fire2 = (row9 >> 4) & 1; // bit 4 is Joystick 1 Fire 2
        
        high = (row9 & 0x07) << 7; // bits 0-2 from J0 (10 bit mode)
        low  = (row6 & 0x7F); // 7 bits
    
        paddle_pos = low | high;

        // Tracking Min and Max
        if (paddle_pos < min_v) min_v = paddle_pos;
        if (paddle_pos > max_v) max_v = paddle_pos;

        // Calculate bits
        bits = 0;
        temp = max_v;
        while (temp > 0) {
            bits++;
            temp >>= 1;
        }

        // Value label and number
        cpct_drawStringM2("Value: ", cpct_getScreenPtr((void*)0xC000, 0, 20), 1);
        uint16_to_str(paddle_pos, str_buf);
        cpct_drawStringM2(str_buf, cpct_getScreenPtr((void*)0xC000, 7, 20), 1);

        // New: Min/Max tracking
        cpct_drawStringM2("Min/Max:", cpct_getScreenPtr((void*)0xC000, 0, 30), 1);
        uint16_to_str(min_v, str_buf);
        cpct_drawStringM2(str_buf, cpct_getScreenPtr((void*)0xC000, 9, 30), 1);
        cpct_drawStringM2("/", cpct_getScreenPtr((void*)0xC000, 15, 30), 1);
        uint16_to_str(max_v, str_buf);
        cpct_drawStringM2(str_buf, cpct_getScreenPtr((void*)0xC000, 17, 30), 1);

        // New: ADC Bits estimation
        cpct_drawStringM2("ADC Bits: ~", cpct_getScreenPtr((void*)0xC000, 0, 40), 1);
        str_buf[0] = '0' + (bits / 10); // Since max bits is around 10
        str_buf[1] = '0' + (bits % 10);
        str_buf[2] = '\0';
        cpct_drawStringM2(str_buf, cpct_getScreenPtr((void*)0xC000, 11, 40), 1);

        // Binary detail of the rows (Shifted down)
        cpct_drawStringM2("Bits 9-7: ", cpct_getScreenPtr((void*)0xC000, 0, 50), 1);
        u8_to_bin_str(row9, str_buf, 3);
        cpct_drawStringM2(str_buf, cpct_getScreenPtr((void*)0xC000, 11, 50), 1);

        cpct_drawStringM2("Bits 6-0:  ", cpct_getScreenPtr((void*)0xC000, 0, 60), 1);
        u8_to_bin_str(row6, str_buf, 7);
        cpct_drawStringM2(str_buf, cpct_getScreenPtr((void*)0xC000, 11, 60), 1);
        
        // Fire 2 status (Shifted down)
        cpct_drawStringM2("Fire: ", cpct_getScreenPtr((void*)0xC000, 0, 70), 1);
        str_buf[0] = '0' + fire2;
        str_buf[1] = '\0';
        cpct_drawStringM2(str_buf, cpct_getScreenPtr((void*)0xC000, 6, 70), 1);
    }

}
