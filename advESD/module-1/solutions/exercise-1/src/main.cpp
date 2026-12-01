/**
 * @file main.cpp
 * @author Faroch Mehri (faroch.mehri@ya.se)
 * @brief Make a program to read a string of max. 16 lowercase letters from terminal and
 *        then conver the string to uppercase and print it to the terminal.
 *        - The read string from terminal shall only contain a to z.
 *
 * @version 0.1
 * @date 2023-02-28
 *
 * @copyright Copyright (c) 2023
 *
 */

#include <Arduino.h>

constexpr int STRLEN{16};

void setup()
{
    Serial.begin(9600);
    delay(2000);
}

void loop()
{
    int len = 0;
    char str[STRLEN + 1]{0};

    Serial.print("Enter a string: ");

    while (len < STRLEN)
    {
        if (0 < Serial.available())
        {
            char chr = Serial.read();

            if ((chr >= 'a') && (chr <= 'z'))
            {
                Serial.printf("%c", chr);
                str[len] = chr;
                len++;
            }
            else if (chr == '\n')
            {
                if (len > 0)
                {
                    break;
                }
                else
                {
                    Serial.println();
                    Serial.print("Enter a string: ");
                }
            }
            else
            {
                ;
            }
        }
    }
    Serial.println();

    for (int i = 0; i < len; i++)
    {
        str[i] = toupper(str[i]);
    }

    Serial.printf("The converted string: %s\n\n", str);
}