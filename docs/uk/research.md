# Сумісність і джерела

[EN](../../RESEARCH.md) · [RU](../ru/research.md) · **UA** · [Головна](README.md)

| Тема | Результат |
|---|---|
| Порт 4.2K-E | [Посібник моделі](https://manuals.plus/m/dcf4c3a44c280052e5c80d007a19e9aaa46e47bebecb6c4b2d9b09ea3cc67acb) позначає №14 як WiFi/RS232 та №13 як порт акумулятора RS485. Штатний моніторинг використовує окремий модуль і кабель. |
| Штатний Wi-Fi | [Опис зв’язку](https://manuals.plus/m/3dd9dd87ac1ec2f772384417d25aae9eff7fd7eb0721a30b7579c6220ebb7c1c) посилається на Wi-Fi Plug Quick Installation Guideline. Маркування модуля та його прошивка невідомі. Назва Wi-Fi не визначає протокол. |
| Modbus | [Проєкт powmr_comm від leodesigner](https://github.com/leodesigner/powmr_comm) містить записи FC03, 2400 8N1, адреса 5 для споріднених моделей. Точного суфікса 4.2K-24V-E у переліку перевірених моделей немає. У тестах використано кадр із цього проєкту. |
| Регістри | [odya](https://github.com/odya-kun/esphome-powmr-hybrid-inverter) описує відмінності полів WiFi-VM і перестановку байтів. Згадка 4.2M не підтверджує сумісності з 4.2K-E. Див. [регістри й розбіжності](protocol.md). |
| Інший протокол | [esphome-pipsolar від syssi](https://github.com/syssi/esphome-pipsolar) опитує PIP Solar через RS232 текстовими командами родини QPIGS. Розгляньте цей варіант у разі текстового обміну. Автоматичний перебір протоколів вимкнено. |
| RS232 | Використовуйте кабель для своєї ревізії інвертора. Звірте позначення сигналів перетворювача з [документацією MAX3232](https://www.ti.com/lit/ds/symlink/max3232.pdf). |
| OLED | [Робочий приклад HW-364B](https://trashpanda.cc/blog/2025-01-08-oled-displays/) використовує GPIO14 SDA й GPIO12 SCL. Для [інших плат](https://dynamic.me/electronics/electronics-development-boards/other-development-boards/esp8266-esp-12f-0-96-inch-oled-development-board) зазначено зворотне розведення або інший USB. Оригінальної схеми MicroUSB V2.1.0 немає. Перевірте підтвердження I²C та зображення. |
| Флешпам’ять | Розмітка потребує 4 МіБ. [Скрипт прошивання](../../scripts/flash.py) перевіряє обсяг командою `flash_id` перед записом. |

## Ліцензії й походження

Парсер, модулі керування й інтерфейс створено для цього проєкту. Реалізації
ESPHome не входять до прошивки. Тести використовують еталонний пакет із проєкту
leodesigner за ліцензією MIT. Карта odya також має ліцензію MIT. Див.
[ліцензії джерел і залежностей](../../licenses/).

PlatformIO завантажує залежності за [platformio.ini](../../platformio.ini).
Збірка використовує ESP8266 Arduino core 3.1.2, ArduinoJson 6.21.5, SSD1306
2.5.13, GFX 2.0.0, BusIO 1.17.4, AsyncMqttClient 0.9.0 й ESPAsyncTCP 2.0.0.

LittleFS містить десять гліфів із
[Bootstrap Icons 1.11.3](https://github.com/twbs/icons/tree/v1.11.3) у форматі
WOFF2. Плата надає шрифт через HTTP. Див.
[ліцензію MIT](../../licenses/Bootstrap-Icons.txt).
