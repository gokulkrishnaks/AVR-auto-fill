#include <avr/io.h>            // AVR I/O register definitions
#include <util/delay.h>        // Delay functions (_delay_ms, _delay_us)

// LCD Pin Configuration (4-bit Mode)
#define LCD_CMD_PORT PORTB     // Command/Data port
#define LCD_DATA_PORT PORTB    // Data port (same as command port)
#define LCD_RS 0               // RS pin connected to PB0
#define LCD_EN 1               // EN pin connected to PB1

// Function Prototypes
void lcd_command(unsigned char cmd);
void lcd_data(unsigned char data);
void lcd_init(void);
void lcd_string(char *str);
void lcd_clear(void);
unsigned char keypad_getkey(void);

int main(void)
{
    // ---------------- Hardware Pin Direction Setup ----------------
    DDRB = 0xF3;   // PB0, PB1 (RS, EN), PB4-PB7 (Data Lines) as OUTPUT
    DDRA = 0xF0;   // PA4-PA7 (Keypad Columns) as OUTPUT, PA0-PA3 (Rows) as INPUT
    DDRD = 0x04;   // PD2 as OUTPUT (Motor Control)
    DDRC = 0x00;   // PC0 (Sensor), PC1 (Push Button) as INPUT

    // Enable pull-up resistors on input pins
    PORTA = 0x0F;  // Pull-ups on keypad row inputs (PA0-PA3)
    PORTC = 0xFF;  // Pull-ups on Sensor (PC0) and Button (PC1)

    // ------------------- LCD Initialization -----------------------
    lcd_init();
    lcd_string("Auto Fill Ready");
    _delay_ms(1000);  // Display startup message for 1 second
    lcd_clear();

    while(1)  // Infinite Loop
    {
        lcd_clear();
        lcd_string("Set Qty 1-9");  // Prompt user for quantity input
        unsigned char qty = keypad_getkey();  // Read key press from keypad

        if(qty >= '1' && qty <= '9')  // If valid quantity (1 to 9)
        {
            lcd_clear();
            lcd_string("Place Bottle");

            // Wait for bottle detection (Sensor at PC0 is active LOW)
            while((PINC & 0x01) == 0x01);

            lcd_clear();
            lcd_string("Filling...");
            PORTD |= (1 << PD2);  // Turn ON motor (PD2 HIGH)

            // Fill for 'qty' seconds unless stopped manually
            for(unsigned char i = 0; i < (qty - '0'); i++)
            {
                // Check if Stop Button is pressed (PC1 Active LOW)
                if((PINC & (1 << PC1)) == 0x00)
                {
                    PORTD &= ~(1 << PD2);  // Turn OFF motor
                    lcd_clear();
                    lcd_string("Stopped!");
                    _delay_ms(1000);
                    break;  // Exit filling loop
                }
                _delay_ms(1000);  // 1-second delay (simulates filling quantity)
            }

            PORTD &= ~(1 << PD2);  // Ensure motor is OFF
            lcd_clear();
            lcd_string("Done!");
            _delay_ms(1000);
        }
    }
}

// ------------------ LCD Control Functions ------------------

// Send Command to LCD in 4-bit Mode
void lcd_command(unsigned char cmd)
{
    LCD_CMD_PORT = (cmd & 0xF0);               // Send higher nibble
    LCD_CMD_PORT &= ~(1 << LCD_RS);            // RS = 0 (Command Mode)
    LCD_CMD_PORT |= (1 << LCD_EN);             // EN = 1 (Enable Pulse Start)
    _delay_ms(1);
    LCD_CMD_PORT &= ~(1 << LCD_EN);            // EN = 0 (Pulse End)
    _delay_ms(1);

    LCD_CMD_PORT = (cmd << 4) & 0xF0;          // Send lower nibble
    LCD_CMD_PORT &= ~(1 << LCD_RS);            // RS = 0
    LCD_CMD_PORT |= (1 << LCD_EN);             // EN = 1
    _delay_ms(1);
    LCD_CMD_PORT &= ~(1 << LCD_EN);            // EN = 0
    _delay_ms(2);
}

// Send Data to LCD (Character)
void lcd_data(unsigned char data)
{
    LCD_DATA_PORT = (data & 0xF0);             // Higher nibble
    LCD_DATA_PORT |= (1 << LCD_RS);            // RS = 1 (Data Mode)
    LCD_DATA_PORT |= (1 << LCD_EN);            // EN = 1
    _delay_ms(1);
    LCD_DATA_PORT &= ~(1 << LCD_EN);           // EN = 0
    _delay_ms(1);

    LCD_DATA_PORT = (data << 4) & 0xF0;        // Lower nibble
    LCD_DATA_PORT |= (1 << LCD_RS);            // RS = 1
    LCD_DATA_PORT |= (1 << LCD_EN);            // EN = 1
    _delay_ms(1);
    LCD_DATA_PORT &= ~(1 << LCD_EN);           // EN = 0
    _delay_ms(2);
}

// LCD Initialization (4-bit Mode)
void lcd_init(void)
{
    _delay_ms(20);                             // LCD Power-on Delay
    lcd_command(0x02);                         // 4-bit mode init
    lcd_command(0x28);                         // 2-line, 5x7 matrix
    lcd_command(0x0C);                         // Display ON, Cursor OFF
    lcd_command(0x06);                         // Auto-increment cursor
    lcd_command(0x01);                         // Clear Display
    _delay_ms(2);
}

// Send a String to LCD
void lcd_string(char *str)
{
    while(*str)
    {
        lcd_data(*str++);  // Send each character
    }
}

// Clear LCD Screen
void lcd_clear(void)
{
    lcd_command(0x01);  // Clear display command
    _delay_ms(2);
}

// ------------------ Keypad Scanning Function ------------------

// Scan 4x4 Matrix Keypad and Return Pressed Key
unsigned char keypad_getkey(void)
{
    unsigned char row, col;
    unsigned char keypad[4][4] = {
        {'1','2','3','A'},
        {'4','5','6','B'},
        {'7','8','9','C'},
        {'*','0','#','D'}
    };

    while(1)
    {
        for(col = 0; col < 4; col++)
        {
            PORTA = ~(0x10 << col);  // Set one column LOW at a time
            _delay_ms(5);

            for(row = 0; row < 4; row++)
            {
                if((PINA & (1 << row)) == 0)  // Keypress detected (Active LOW)
                {
                    _delay_ms(50);  // Debounce delay
                    while((PINA & (1 << row)) == 0);  // Wait for key release
                    return keypad[row][col];  // Return key value
                }
            }
        }
    }
}
