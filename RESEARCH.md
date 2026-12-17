# Совместимость и источники

| Вопрос | Результат |
|---|---|
| Порт 4.2K-E | Модельное руководство обозначает №14 WiFi/RS232 и №13 battery/RS485. Штатный мониторинг использует отдельный модуль и кабель. [Руководство](https://manuals.plus/m/dcf4c3a44c280052e5c80d007a19e9aaa46e47bebecb6c4b2d9b09ea3cc67acb) |
| Штатный Wi-Fi | Руководство ссылается на Wi-Fi Plug Quick Installation Guideline. Точная маркировка установленного модуля и его прошивка неизвестны. Маркетинговое название Wi-Fi не определяет протокол. [Описание штатной связи](https://manuals.plus/m/3dd9dd87ac1ec2f772384417d25aae9eff7fd7eb0721a30b7579c6220ebb7c1c) |
| Modbus | leodesigner приводит захваты FC03, slave 5 и 2400 8N1 для родственных моделей. В его списке испытанных моделей нет точного суффикса 4.2K-24V-E. Из проекта взят тестовый вектор. [powmr_comm](https://github.com/leodesigner/powmr_comm) |
| Регистры | odya документирует WiFi-VM, разный состав полей и перестановку байтов. В списках фигурирует 4.2M, что не подтверждает 4.2K-E. Адреса и разночтения собраны в [профиле](PROTOCOL.md). [Конфигурация odya](https://github.com/odya-kun/esphome-powmr-hybrid-inverter) |
| Альтернативный протокол | syssi реализует опрос PIP Solar по RS232 с текстовыми командами семейства QPIGS. Это отдельная гипотеза при текстовом захвате. Автоматический перебор протоколов отключён. [esphome-pipsolar](https://github.com/syssi/esphome-pipsolar) |
| RJ45 | В PDF Academy и описании leodesigner выводы 1/2 имеют противоположные направления. Указания по MAX3232 в PDF следует сверять с datasheet. Питание и бюджет тока для экземпляра 4.2K-E не подтверждены. [Module Connection Description](https://community.powmr.com/wp-content/uploads/2025/07/Module-Connection-Description-1.pdf) · [Применимость Academy](https://community.powmr.com/home-assistant-integration/) |
| OLED | Рабочий пример HW-364B использует GPIO14 SDA и GPIO12 SCL. В продаже встречается обратное описание и другая версия USB. Первичная схема именно MicroUSB V2.1.0 не найдена. Проверка ACK и изображения обязательна. [Пример HW-364B](https://trashpanda.cc/blog/2025-01-08-oled-displays/) · [Описание другой платы](https://dynamic.me/electronics/electronics-development-boards/other-development-boards/esp8266-esp-12f-0-96-inch-oled-development-board) |
| Flash | Разметка рассчитана на 4 МиБ. Перед записью [скрипт прошивки](scripts/flash.py) проверяет объём памяти командой `flash_id`. |

## Лицензии и происхождение

Парсер, менеджеры и интерфейс написаны для этого проекта. Реализации
ESPHome не включены в прошивку. Эталонный пакет из MIT-проекта leodesigner
используется в тестах. Проект odya публикует карту под MIT. Лицензии
источников и поставляемых зависимостей см. в [licenses](licenses/).
PlatformIO загружает версии согласно [platformio.ini](platformio.ini).
Сборка использует ESP8266 Arduino core 3.1.2, ArduinoJson 6.21.5,
SSD1306 2.5.13, GFX 2.0.0, BusIO 1.17.4, AsyncMqttClient 0.9.0 и
ESPAsyncTCP 2.0.0.

В LittleFS включены десять глифов из Bootstrap Icons 1.11.3 в формате WOFF2.
Шрифт выдаётся устройством по HTTP. [Bootstrap Icons](https://github.com/twbs/icons/tree/v1.11.3) ·
[лицензия MIT](licenses/Bootstrap-Icons.txt)
