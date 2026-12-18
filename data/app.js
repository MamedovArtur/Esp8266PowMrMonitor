"use strict";
const $ = (id) => document.getElementById(id);
const lex = {};
function words(keys, ru, uk, en) {
  const values = [ru, uk, en].map((s) => s.split("|"));
  keys.split(" ").forEach((key, i) => {
    lex[key] = values.map((row) => row[i]);
  });
}
words(
  "overview history diagnostics settings grid pv inverter battery load online offline sim scan save saved pollOff pollOn wait err ago",
  "Обзор|История|Диагностика|Настройки|Сеть|Солнце|Инвертор|Аккумулятор|Нагрузка|Инвертор подключён|Нет связи|Тестовые данные|Найти сети|Сохранить и перезапустить|Настройки сохранены|Пассивное наблюдение|Читать профиль WiFi-VM|Ожидание|Ошибка|Время с запуска, мин",
  "Огляд|Історія|Діагностика|Налаштування|Мережа|Сонце|Інвертор|Акумулятор|Навантаження|Інвертор підключено|Немає зв’язку|Тестові дані|Знайти мережі|Зберегти й перезапустити|Налаштування збережено|Пасивне спостереження|Читати профіль WiFi-VM|Очікування|Помилка|Час від запуску, хв",
  "Overview|History|Diagnostics|Settings|Grid|Solar|Inverter|Battery|Load|Inverter connected|No connection|Test data|Scan networks|Save and restart|Settings saved|Passive listening|Poll WiFi-VM profile|Waiting|Error|Minutes since boot",
);
words(
  "displayMode homeOnly autoScroll buttonOnly",
  "Режим OLED|Только главный экран|Автопрокрутка|Переключение кнопкой",
  "Режим OLED|Лише головний екран|Автопрокручування|Перемикання кнопкою",
  "OLED mode|Home screen only|Auto-scroll|Button navigation",
);
words(
  "testModes simulationMode off day mains blackout",
  "Тестовые сценарии|Сценарий|Нет|День|Сеть|Блэкаут",
  "Тестові сценарії|Сценарій|Немає|День|Мережа|Блекаут",
  "Test scenarios|Scenario|None|Day|Grid|Blackout",
);
words(
  "wifiSettings account deviceSettings chooseNetwork noNetworks scanTimeout theme",
  "Wi-Fi|Пароль настроек|Устройство|Выберите сеть|Сети не найдены|Поиск не завершён|Сменить тему",
  "Wi-Fi|Пароль налаштувань|Пристрій|Виберіть мережу|Мереж не знайдено|Пошук не завершено|Змінити тему",
  "Wi-Fi|Settings password|Device|Choose a network|No networks found|Scan timed out|Change theme",
);
words(
  "language gridLive gridAbsent chargeDirection dischargeDirection idleCurrent",
  "Язык интерфейса|Есть напряжение|Нет напряжения|Заряд|Разряд|Ток отсутствует",
  "Мова інтерфейсу|Є напруга|Немає напруги|Заряд|Розряд|Струм відсутній",
  "Interface language|Voltage present|No voltage|Charging|Discharging|No current",
);
words("min_free_heap heap_fragmentation max_free_block uart_errors mqtt_connected reset_code boot_id min_heap_since_boot history_format lastValue",
  "Минимум RAM за минуту|Фрагментация памяти|Крупнейший свободный блок|Ошибки UART за минуту|Подключение MQTT|Причина запуска|Сеанс загрузки|Минимум RAM с запуска|Формат истории|Последнее",
  "Мінімум RAM за хвилину|Фрагментація пам’яті|Найбільший вільний блок|Помилки UART за хвилину|З’єднання MQTT|Причина запуску|Сеанс запуску|Мінімум RAM від запуску|Формат історії|Останнє",
  "Minimum RAM per minute|Heap fragmentation|Largest free block|UART errors per minute|MQTT connection|Reset reason|Boot session|Minimum RAM since boot|History format|Last");
words("powerOn hardwareWdt exceptionReset softwareWdt softReset deepSleep externalReset",
  "Питание|Аппаратный WDT|Исключение|Программный WDT|Программный сброс|Выход из сна|Внешний сброс",
  "Живлення|Апаратний WDT|Виняток|Програмний WDT|Програмне скидання|Вихід зі сну|Зовнішнє скидання",
  "Power on|Hardware WDT|Exception|Software WDT|Software reset|Wake from sleep|External reset");
function resetLabel(n) {
  const name=["powerOn","hardwareWdt","exceptionReset","softwareWdt","softReset","deepSleep","externalReset"][n];
  return name ? n+" · "+t(name) : String(n);
}
words("last_fault_stage max_loop_us slowest_stage max_stage_us",
  "Этап перед сбоем|Самый долгий цикл, мкс|Самый долгий этап|Длительность этапа, мкс",
  "Етап перед збоєм|Найдовший цикл, мкс|Найдовший етап|Тривалість етапу, мкс",
  "Stage before fault|Longest loop, µs|Slowest stage|Longest stage, µs");
words("reset_reason", "Причина последнего запуска", "Причина останнього запуску", "Last reset reason");
words("pairing currentPassword repeatPassword confirmChange cancel wrongPassword advanced",
  "Сопряжение|Текущий пароль настроек|Повторите новый пароль|Подтвердите изменение|Отмена|Неверный пароль|Дополнительно",
  "Сполучення|Поточний пароль налаштувань|Повторіть новий пароль|Підтвердьте зміну|Скасувати|Неправильний пароль|Додатково",
  "Pairing|Current settings password|Repeat new password|Confirm change|Cancel|Incorrect password|Advanced");
words("setupHint",
  "Выберите домашнюю сеть 2,4 ГГц. После сохранения плата перезапустится и получит адрес по DHCP.",
  "Виберіть домашню мережу 2,4 ГГц. Після збереження плата перезапуститься й отримає адресу через DHCP.",
  "Choose your home 2.4 GHz network. After saving, the board restarts and uses DHCP.");
words("pairRequired",
  "Для установки пароля удерживайте кнопку D0 5 секунд и подключитесь к PowMR-Setup.",
  "Щоб задати пароль, утримуйте кнопку D0 5 секунд і підключіться до PowMR-Setup.",
  "To set a password, hold D0 for 5 seconds and join PowMR-Setup.");
words("passwordHint",
  "8–32 байта, кроме 00000000. Этот пароль также используется для OTA.",
  "8–32 байти, крім 00000000. Цей пароль також використовується для OTA.",
  "8–32 bytes, excluding 00000000. OTA uses this password too.");
words("keepPassword",
  "Оставьте оба поля пустыми, чтобы сохранить текущий пароль настроек.",
  "Залиште обидва поля порожніми, щоб зберегти поточний пароль налаштувань.",
  "Leave both fields blank to keep your current settings password.");
words("mismatch", "Пароли не совпадают", "Паролі не збігаються", "Passwords do not match");
words("pairDone",
  "Настройки сохранены. Подключитесь к домашней сети и откройте адрес платы.",
  "Налаштування збережено. Підключіться до домашньої мережі й відкрийте адресу плати.",
  "Settings saved. Rejoin your home network and open the board’s address.");
words("expired",
  "Сопряжение завершено. Для повтора удерживайте D0 5 секунд.",
  "Сполучення завершено. Для повтору утримуйте D0 5 секунд.",
  "Pairing ended. Hold D0 for 5 seconds to try again.");
words("wifiInvalid", "Проверьте SSID и пароль Wi-Fi", "Перевірте SSID й пароль Wi-Fi", "Check the SSID and Wi-Fi password");
words("scenario", "Тестовый сценарий", "Тестовий сценарій", "Test scenario");
const groups = [
  ["grid", "grid_present_calc grid_v grid_hz grid_w bypass"],
  [
    "battery",
    "battery_v charge_a discharge_a battery_a_calc charge_w_calc discharge_w_calc soc charging_calc bms battery_c",
  ],
  ["load", "load_w load_va load_pct source"],
  ["pv", "pv_v pv_a_calc pv_w mppt"],
  ["inverter", "model linkStatus output_v output_hz inverter_c mode error warning inverter_firmware"],
];
words(
  "grid_present_calc grid_v grid_hz grid_w bypass battery_v charge_a discharge_a battery_a_calc charge_w_calc discharge_w_calc soc charging_calc bms battery_c output_v output_hz load_w load_va load_pct source pv_v pv_a_calc pv_w mppt inverter_c mode error warning model inverter_firmware",
  "Сеть есть · расч.|Напряжение|Частота|Мощность|Байпас|Напряжение АКБ|Ток заряда|Ток разряда|Ток АКБ · расч.|Заряд · расч.|Разряд · расч.|SOC|Зарядка · расч.|Связь BMS|Температура АКБ|Напряжение выхода|Частота выхода|Активная мощность|Полная мощность|Нагрузка|Источник|Напряжение PV|Ток PV · расч.|Мощность PV|MPPT|Температура инвертора|Режим|Ошибка|Предупреждение|Модель|Версия ПО",
  "Мережа є · розр.|Напруга|Частота|Потужність|Байпас|Напруга АКБ|Струм заряду|Струм розряду|Струм АКБ · розр.|Заряд · розр.|Розряд · розр.|SOC|Заряджання · розр.|Зв’язок BMS|Температура АКБ|Вихідна напруга|Вихідна частота|Активна потужність|Повна потужність|Навантаження|Джерело|Напруга PV|Струм PV · розр.|Потужність PV|MPPT|Температура інвертора|Режим|Помилка|Попередження|Модель|Версія ПЗ",
  "Grid present · calc.|Voltage|Frequency|Power|Bypass|Battery voltage|Charge current|Discharge current|Battery current · calc.|Charging · calc.|Discharging · calc.|SOC|Charging state · calc.|BMS link|Battery temperature|Output voltage|Output frequency|Active power|Apparent power|Load|Source|PV voltage|PV current · calc.|PV power|MPPT|Inverter temperature|Mode|Fault|Warning|Model|Firmware",
);
words(
  "ssid wifiPass admin hostname broker mqttPort user mqttPass prefix ip gateway mask dns baud slave poll",
  "SSID|Пароль Wi-Fi|Новый пароль настроек|Имя устройства|Сервер MQTT|Порт MQTT|Пользователь MQTT|Пароль MQTT|Префикс топиков|IP (пусто для DHCP)|Шлюз|Маска|DNS|Скорость UART|Адрес Modbus|Профиль RS232",
  "SSID|Пароль Wi-Fi|Новий пароль налаштувань|Ім’я пристрою|Сервер MQTT|Порт MQTT|Користувач MQTT|Пароль MQTT|Префікс тем|IP (порожньо для DHCP)|Шлюз|Маска|DNS|Швидкість UART|Адреса Modbus|Профіль RS232",
  "SSID|Wi-Fi password|New settings password|Hostname|MQTT broker|MQTT port|MQTT username|MQTT password|Topic prefix|IP (empty for DHCP)|Gateway|Netmask|DNS|UART baud|Modbus address|RS232 profile",
);
words(
  "firmware build uart success crc timeouts invalid exceptions bytes last_packet free_heap rssi uptime_s flash_bytes ota_free oled_sda oled_scl oled_address last_good_age_ms",
  "Версия монитора|Сборка|UART|Успешные ответы|Ошибки CRC|Таймауты|Ошибки формата|Исключения Modbus|Принято байт|Последний кадр|Свободная RAM, Б|RSSI, дБм|Время работы, с|Flash, Б|Место OTA, Б|SDA GPIO|SCL GPIO|Адрес OLED|После ответа, мс",
  "Версія монітора|Збірка|UART|Успішні відповіді|Помилки CRC|Таймаути|Помилки формату|Винятки Modbus|Прийнято байтів|Останній кадр|Вільна RAM, Б|RSSI, дБм|Час роботи, с|Flash, Б|Місце OTA, Б|SDA GPIO|SCL GPIO|Адреса OLED|Від відповіді, мс",
  "Monitor firmware|Build|UART|Successful requests|CRC errors|Timeouts|Invalid frames|Modbus exceptions|Received bytes|Last frame|Free RAM, B|RSSI, dBm|Uptime, s|Flash, B|OTA space, B|SDA GPIO|SCL GPIO|OLED address|Last good reply, ms ago",
);
words(
  "inverterSettings parameter currentValue newValue applyInv buzzer sourceBeep bypass chargePriority outputPriority totalCurrent gridCurrent",
  "Настройки инвертора|Параметр|Сейчас на инверторе|Новое значение|Применить|Звуковая сигнализация|Сигнал при потере основного источника|Байпас при перегрузке|Источник заряда АКБ|Источник питания нагрузки|Общий лимит тока заряда|Лимит тока заряда от сети",
  "Налаштування інвертора|Параметр|Зараз на інверторі|Нове значення|Застосувати|Звукова сигналізація|Сигнал при втраті основного джерела|Байпас при перевантаженні|Джерело заряду АКБ|Джерело живлення навантаження|Загальний ліміт струму заряду|Ліміт струму заряду від мережі",
  "Inverter settings|Parameter|Current inverter value|New value|Apply|Audible alarm|Beep on primary source loss|Overload bypass|Battery charging source|Load power source|Total charge current limit|Grid charge current limit",
);
words(
  "invOff invOn gridFirst solarFirst bothSources solarOnly chooseInv invOffline pending confirmed changed unconfirmed",
  "Выкл.|Вкл.|Сначала сеть|Сначала солнце|Солнце и сеть|Только солнце|Выберите значение|Ожидаем данные от инвертора|Проверяем изменение…|Подтверждено инвертором|Значение изменилось до записи|Изменение не подтверждено",
  "Вимк.|Увімк.|Спочатку мережа|Спочатку сонце|Сонце й мережа|Тільки сонце|Виберіть значення|Очікуємо дані від інвертора|Перевіряємо зміну…|Підтверджено інвертором|Значення змінилося до запису|Зміну не підтверджено",
  "Off|On|Grid first|Solar first|Solar and grid|Solar only|Choose a value|Waiting for inverter data|Checking change…|Confirmed by inverter|Value changed before write|Change unconfirmed",
);
words("syncClock period custom fromLocal toLocal showRange parameters csvRange csvAll lastSync unsynced holdover browser",
  "Синхронизировать|Период|Свой диапазон|С (Киев)|По (Киев)|Показать|Параметры графиков|CSV за период|Весь CSV|Синхронизация|Ожидание времени|Внутренний отсчёт|Браузер",
  "Синхронізувати|Період|Свій діапазон|Від (Київ)|До (Київ)|Показати|Параметри графіків|CSV за період|Весь CSV|Синхронізація|Очікування часу|Внутрішній відлік|Браузер",
  "Synchronize|Period|Custom range|From (Kyiv)|To (Kyiv)|Show|Chart parameters|Range CSV|Full CSV|Last sync|Waiting for time|Holdover|Browser");
words("grid_seconds load_wh charge_wh discharge_wh discoveryPrefix",
  "Наличие сети, с|Энергия нагрузки, Вт·ч|Энергия заряда, Вт·ч|Энергия разряда, Вт·ч|Префикс MQTT Discovery",
  "Наявність мережі, с|Енергія навантаження, Вт·год|Енергія заряду, Вт·год|Енергія розряду, Вт·год|Префікс MQTT Discovery",
  "Grid present, s|Load energy, Wh|Charge energy, Wh|Discharge energy, Wh|MQTT discovery prefix");
words("noSamples","Нет данных за период","Немає даних за період","No data in this period");
words("linkStatus","Связь","Зв’язок","Connection");
words("profile autoProfile genericProfile profileHelp readOnly identified manualProfile",
  "Профиль инвертора|Автоопределение|WiFi-VM · общий|Для автоопределения включите опрос. Если инвертор не сообщает модель, используется общий профиль.|Только чтение. Для записи нужны активный опрос и ручной выбор поддерживаемой модели.|Определено автоматически|Выбрано вручную",
  "Профіль інвертора|Автовизначення|WiFi-VM · загальний|Для автовизначення ввімкніть опитування. Якщо інвертор не повідомляє модель, діє загальний профіль.|Лише читання. Для запису потрібні активне опитування й ручний вибір підтримуваної моделі.|Визначено автоматично|Вибрано вручну",
  "Inverter profile|Auto-detect|WiFi-VM · generic|Enable polling for detection. If the inverter provides no known model, the generic profile applies.|Read only. Enable polling and manually select a supported model to write settings.|Auto-detected|Selected manually");
words("allowUnverified lockedProfile",
  "Разрешить запись на непроверенной модели|Запись выключена. Разрешение можно дать в настройках профиля инвертора.",
  "Дозволити запис на неперевіреній моделі|Запис вимкнено. Дозвіл можна надати в налаштуваннях профілю інвертора.",
  "Allow writes on an unverified model|Writes are disabled. You can allow them in the inverter profile settings.");
words("experimentalProfile",
  "Совместимость предполагается. Перед опросом проверьте порт RS232 и протокол WiFi-VM. Перед записью сверьте карту регистров.",
  "Сумісність імовірна. Перед опитуванням перевірте порт RS232 і протокол WiFi-VM. Перед записом звірте карту регістрів.",
  "Compatibility is unconfirmed. Verify RS232 and WiFi-VM before polling. Check the register map before writing.");
words("espHomeLimits",
  "Запись не проверена. Сверьте режимы и токи с меню вашей ревизии инвертора.",
  "Запис не перевірено. Звірте режими та струми з меню вашої ревізії інвертора.",
  "Writes are unverified. Check modes and currents against your inverter’s menu before saving.");
words("swapPower swapHelp",
  "Поменять полную и активную мощность местами|Меняет назначение регистров 4512 и 4513 для новых измерений. Сверьте Вт и ВА с экраном инвертора.",
  "Поміняти повну й активну потужність місцями|Змінює призначення регістрів 4512 і 4513 для нових вимірювань. Звірте Вт і ВА з дисплеєм інвертора.",
  "Swap apparent and active power|Swaps registers 4512 and 4513 for new readings. Check W and VA against the inverter display.");
const language = ["ru", "uk", "en"];
let pairing = false, passwordSet = false, expiresAt = 0;
let lang = language.includes(localStorage.lang) ? localStorage.lang : "en",
  tab = "overview",
  state = null,
  busy = false;
const t = (k) => lex[k]?.[language.indexOf(lang)] || k;
function el(tag, txt, parent) {
  const node = document.createElement(tag);
  if (txt != null) node.textContent = txt;
  if (parent) parent.append(node);
  return node;
}
async function api(path, opts) {
  const r = await fetch(path, { signal: AbortSignal.timeout(12000), ...opts });
  if (!r.ok) throw Error(r.status);
  return r;
}
function post(path, data, password) {
  const headers = { "X-PowMR": "1" };
  if (password !== undefined) {
    const bytes = new TextEncoder().encode(":" + password);
    headers.Authorization = "Basic " + btoa(String.fromCharCode(...bytes));
  }
  return api(path, {
    method: "POST", headers, body: new URLSearchParams(data),
    credentials: "omit", redirect: "error",
  });
}
function saveChange(path, data, summary) {
  if (!passwordSet) {
    if (pairing && path === "/api/pair") return post(path, data);
    throw Error(t("pairRequired"));
  }
  const dialog = $("authorize"), form = $("auth-form");
  const field = $("current-password"), submit = form.querySelector("[type=submit]");
  const cancel = $("auth-cancel");
  if (dialog.open) return Promise.resolve(null);
  $("auth-summary").textContent = summary;
  $("auth-error").textContent = "";
  field.value = "";
  return new Promise((resolve, reject) => {
    function finish() {
      field.value = "";
      form.onsubmit = cancel.onclick = dialog.oncancel = null;
      dialog.close();
    }
    cancel.onclick = () => { finish(); resolve(null); };
    dialog.oncancel = event => {
      event.preventDefault();
      if (!submit.disabled) cancel.click();
    };
    form.onsubmit = async event => {
      event.preventDefault();
      if (submit.disabled) return;
      submit.disabled = cancel.disabled = true;
      try {
        const request = post(path, data, field.value);
        field.value = "";
        const response = await request;
        finish();
        resolve(response);
      } catch (error) {
        if (error.message === "401") {
          $("auth-error").textContent = t("wrongPassword");
          field.focus();
        } else {
          finish();
          reject(error);
        }
      } finally {
        submit.disabled = cancel.disabled = false;
      }
    };
    dialog.showModal();
  });
}
function value(k, v) {
  if (v == null || v === "") return "N/A";
  const unit =
    {
      min_free_heap: "B", max_free_block: "B", min_heap_since_boot: "B",
      heap_fragmentation: "%",
      soc: "%",
      load_pct: "%",
      battery_c: "°C",
      inverter_c: "°C",
      load_va: "VA",
    }[k] ||
    { v: "V", w: "W", a: "A", hz: "Hz" }[
      k
        .replace(/_calc$/, "")
        .split("_")
        .pop()
    ] ||
    "";
  return (
    String(typeof v === "number" ? Number(v.toFixed(2)) : v) +
    (unit ? " " + unit : "")
  );
}
function pair(dl, k, v) {
  el("dt", t(k), dl);
  const cell = el("dd", value(k, v), dl);
  if (v == null) cell.className = "missing";
}
words("overviewTiles summaryTiles detailTiles",
  "Плитки обзора|Сводка|Подробные параметры",
  "Плитки огляду|Зведення|Детальні параметри",
  "Overview tiles|Summary|Detailed parameters");
words("powerMap dailyEnergy today yesterday week charge discharge recorded solarEstimate",
  "Потоки энергии|Энергия · кВт·ч|Сегодня|Вчера|7 дней|Заряд|Разряд|Минут в архиве|≈ по средней мощности солнца за записанные минуты",
  "Потоки енергії|Енергія · кВт·год|Сьогодні|Вчора|7 днів|Заряд|Розряд|Хвилин в архіві|≈ за середньою потужністю сонця за записані хвилини",
  "Power flow|Energy · kWh|Today|Yesterday|7 days|Charge|Discharge|Recorded minutes|≈ based on mean solar power over recorded minutes");
const tileGroups = {
  summaryTiles: ["grid", "pv", "battery", "load", "powerMap", "dailyEnergy"],
  detailTiles: groups.map(([name]) => name),
};
const tileStorageKey = "powmr.overview.hidden";
function readHiddenTiles() {
  try {
    const saved = JSON.parse(localStorage.getItem(tileStorageKey));
    if (Array.isArray(saved)) return new Set(saved.filter(key => typeof key === "string"));
  } catch {}
  return new Set();
}
const hiddenTiles = readHiddenTiles();
function setupTileOptions() {
  const options = $("tile-options");
  options.replaceChildren();
  for (const [section, names] of Object.entries(tileGroups)) {
    const group = el("fieldset", null, options);
    el("legend", t(section), group);
    for (const name of names) {
      const key = section + "." + name;
      const label = el("label", null, group);
      const box = el("input", null, label);
      box.type = "checkbox";
      box.checked = !hiddenTiles.has(key);
      el("span", t(name), label);
      box.onchange = () => {
        if (box.checked) hiddenTiles.delete(key);
        else hiddenTiles.add(key);
        localStorage.setItem(tileStorageKey, JSON.stringify([...hiddenTiles]));
        render();
      };
    }
  }
}
function overviewCard(name, symbol, metric) {
  const card = el("article", null, $("flow"));
  card.hidden = hiddenTiles.has("summaryTiles." + name);
  const heading = el("h2", null, card);
  icon(symbol, heading);
  el("span", t(name), heading);
  card.dataset.metric = metric;
  const [number, unit] = value(metric, state.metrics[metric]).split(" ");
  const reading = el("b", number, card);
  if (unit) el("span", " " + unit, reading);
  const canvas = el("canvas", null, card);
  canvas.className = "trend";
  canvas.dataset.metric = metric;
  canvas.setAttribute("aria-hidden", "true");
  drawTrend(canvas);
  return card;
}
function connectionStatus() {
  const mode = !state?.fresh
    ? "offline"
    : state.build === "simulation"
      ? "sim"
      : "online";
  const dot = $("status");
  dot.dataset.mode = mode;
  dot.title = t(mode);
  dot.setAttribute("aria-label", t(mode));
  dot.hidden = false;
  return mode;
}
function renderPower(m) {
  function branch(name, symbol, metric, direction, live) {
    const node = $("node-" + name);
    const line = ["load", "battery"].includes(name) ? node.previousElementSibling : node.nextElementSibling;
    if (!node.children.length) {
      const label = el("span", null, node);
      icon(symbol, label);
      el("span", null, label);
      el("b", null, node);
    }
    node.firstChild.lastChild.textContent = t(name);
    node.lastChild.textContent = m[metric] == null ? "—" : value(metric, m[metric]);
    line.className = direction > 0 ? "forward" : direction < 0 ? "reverse" : live ? "present" : "";
    line.style.color = node.style.color = seriesColor(metric);
  }
  branch("grid", "plug", "grid_v", 0, m.grid_present_calc);
  branch("pv", "sun", "pv_w", m.pv_w > 0);
  branch("load", "bolt", "load_w", m.load_w > 0);
  branch("battery", "battery", "battery_a_calc", m.battery_a_calc);
  $("node-battery").title = t("battery_a_calc");
}
function render() {
  if (!state) return;
  const m = state.metrics;
  const link = connectionStatus();
  $("power-map").hidden = hiddenTiles.has("summaryTiles.powerMap");
  $("daily").hidden = hiddenTiles.has("summaryTiles.dailyEnergy");
  $("energy").hidden = $("daily").hidden && $("power-map").hidden;
  if (!$("power-map").hidden) renderPower(state.fresh ? m : {});
  $("flow").replaceChildren();
  const grid = overviewCard("grid", "plug", "grid_v");
  const present = m.grid_present_calc;
  el(
    "small",
    present == null ? "N/A" : t(present ? "gridLive" : "gridAbsent"),
    grid,
  );

  overviewCard("pv", "sun", "pv_w");
  const current = m.battery_a_calc;
  const battery = overviewCard(
    "battery",
    "battery",
    "battery_a_calc",
  );
  battery.querySelector("b").title = t("battery_a_calc");
  if (current != null) {
    const direction =
      current > 0
        ? "↓ " + t("chargeDirection")
        : current < 0
          ? "↑ " + t("dischargeDirection")
          : t("idleCurrent");
    el("small", direction, battery);
  }
  el(
    "small",
    "SOC " + value("soc", m.soc) + " · " + value("battery_v", m.battery_v),
    battery,
  );
  overviewCard("load", "bolt", "load_w");
  $("flow").hidden = !$("flow").querySelector("article:not([hidden])");
  $("cards").replaceChildren();
  for (const [group, fields] of groups) {
    if (hiddenTiles.has("detailTiles." + group)) continue;
    const card = el("article", null, $("cards"));
    el("h2", t(group), card);
    const dl = el("dl", null, card);
    for (const k of fields.split(" ")) {
      let reading = k === "linkStatus" ? t(link) : m[k] ?? state[k];
      if (k === "model" && state.build !== "simulation" && state.profile != null)
        reading += " · " + t(state.identified ? "identified" : state.profile ? "manualProfile" : "autoProfile");
      if (group === "inverter" && reading == null && !["output_v", "output_hz"].includes(k)) continue;
      pair(dl, k, reading);
    }
  }
  $("cards").hidden = !$("cards").childElementCount;
}
const invKeys = ["buzzer", "sourceBeep", "bypass", "chargePriority", "outputPriority", "totalCurrent", "gridCurrent"];
let inverterData = null, sendingInv = false;
function inverterValue(key, value) {
  if (value == null) return "—";
  if (key >= 5) return value + " A";
  if (key === 3 && inverterData?.solarFirstCode === 0)
    return t(["solarFirst", "bothSources", "solarOnly"][value] ?? String(value));
  const labels = key === 3 ? ["gridFirst", "solarFirst", "bothSources", "solarOnly"]
    : key === 4 ? ["USB", "SUB", "SBU", "MKS"] : ["invOff", "invOn"];
  return t(labels[value] ?? String(value));
}
function setupInverterForm() {
  const container = $("inv-forms");
  container.replaceChildren();
  invKeys.forEach((name, key) => {
    const form = el("form", null, container);
    const heading = el("h2", t(name), form);
    heading.id = "inv-heading-" + key;
    form.setAttribute("aria-labelledby", heading.id);
    const current = el("p", null, form);
    el("span", t("currentValue") + " · ", current);
    el("strong", "—", current);
    const label = el("label", null, form);
    el("span", t("newValue"), label);
    const select = el("select", null, label);
    select.onchange = renderInverter;
    el("button", t("applyInv"), form);
    form.onsubmit = event => applyInverter(event, key);
  });
  renderInverter();
}
function renderInverter() {
  const data = inverterData;
  Array.from($("inv-forms").children).forEach((form, key) => {
    const [current, min, max, step, extra] = data?.settings[key] || [];
    const select = form.querySelector("select");
    const signature = JSON.stringify([current, min, max, step, extra, data?.profile]);
    if (signature !== select.dataset.signature) {
      select.dataset.signature = signature;
      select.replaceChildren();
      el("option", t("chooseInv"), select).value = "";
      if (extra != null) el("option", inverterValue(key, extra), select).value = extra;
      for (let v = min; v <= max && step > 0; v += step)
        el("option", inverterValue(key, v), select).value = v;
    }
    form.querySelector("strong").textContent = inverterValue(key, current);
    select.disabled = sendingInv || !data?.writable || !data?.fresh || current == null || data.status === "pending";
    form.querySelector("button").disabled = select.disabled || !select.value || Number(select.value) === current;
  });
  const status = [];
  if (data?.writable === false) status.push(t(data.espHomeLimits && !data.allowUnverified ? "lockedProfile" : "readOnly"));
  if (data?.espHomeLimits) status.push(t("espHomeLimits"));
  if (!data?.fresh) status.push(t("invOffline"));
  if (data && data.status !== "idle")
    status.push(t(invKeys[data.setting]) + " → " + inverterValue(data.setting, data.target) + " · " + t(data.status));
  $("inv-status").textContent = status.join(" · ");
}
async function applyInverter(event, setting) {
  event.preventDefault();
  const form = event.currentTarget;
  if (form.querySelector("button").disabled) return;
  const select = form.querySelector("select");
  const expected = inverterData.settings[setting][0];
  const value = Number(select.value);
  const summary = t(invKeys[setting]) + " · " +
    inverterValue(setting, expected) + " → " + inverterValue(setting, value);
  sendingInv = true;
  renderInverter();
  try {
    if (!await saveChange("/api/inverter", {setting, expected, value}, summary)) return;
    select.value = "";
    inverterData = await (await api("/api/inverter")).json();
  } catch (e) {
    inverterData = null;
    fail(e);
  } finally {
    sendingInv = false;
    renderInverter();
  }
}
function selectTab(id) {
  tab = id;
  for (const b of $("tabs").children)
    b.setAttribute("aria-current", String(b.dataset.id === id));
  for (const s of document.querySelectorAll("main > section")) s.hidden = s.id !== id;
  if (id === "settings") loadConfig().catch(fail);
  else update();
}
function translations() {
  document.documentElement.lang = lang;
  $("lang").value = lang;
  $("theme").replaceChildren();
  icon("theme", $("theme"));
  $("theme").title = t("theme");
  $("theme").setAttribute("aria-label", t("theme"));
  document
    .querySelectorAll("[data-t]")
    .forEach((e) => (e.textContent = t(e.dataset.t)));
  if (pairing) {
    $("tabs").hidden = true;
    $("settings-title").textContent = t("pairing");
    for (const item of document.querySelectorAll(".display-settings")) item.hidden = true;
    $("settings").hidden = false;
    showPairingNote();
    return;
  }
  $("tabs").replaceChildren();
  for (const id of ["overview", "diagnostics", "settings", "inverterSettings"]) {
    const b = el("button", t(id), $("tabs"));
    b.dataset.id = id;
    b.onclick = () => selectTab(id);
  }
  setupTileOptions();
  historyLabels();
  setupInverterForm();
  render();
  selectTab(tab);
}
function icon(name, parent) {
  const mark = el("span", null, parent);
  mark.className = "icon icon-" + name;
  mark.setAttribute("aria-hidden", "true");
  return mark;
}
function action(parent, symbol, text, type) {
  const button = el("button", null, parent);
  button.type = type;
  button.title = t(text);
  button.setAttribute("aria-label", t(text));
  icon(symbol, button);
  return button;
}
function addField(container, key, cfg) {
  const label = el("label", null, container);
  el("span", t(key), label);
  const choices =
    key === "profile" ? ["autoProfile", "genericProfile", ...cfg.profiles.slice(2)] :
    key === "simulationMode"
      ? ["off", "day", "mains", "blackout"]
      : key === "displayMode"
        ? ["homeOnly", "autoScroll", "buttonOnly"]
        : key === "poll"
          ? ["pollOff", "pollOn"]
          : null;
  const input = el(choices ? "select" : "input", null, label);
  input.name = key;
  if (choices) choices.forEach((k, i) => {
    if (k) el("option", t(k), input).value = i;
  });
  if (["wifiPass", "mqttPass", "admin", "repeatPassword"].includes(key)) {
    input.type = "password";
    input.autocomplete = "new-password";
  }
  input.value =
    cfg[key] ?? (key === "displayMode" ? 1 : key === "simulationMode" ? 0 : "");
  if (key === "admin" || key === "repeatPassword") {
    input.required = !pairing || !passwordSet;
    input.maxLength = 32;
  }
  if (key === "ssid") input.required = pairing;
  return input;
}
async function scanNetworks(button, ssid, list, output) {
  button.disabled = true;
  output.textContent = t("wait");
  try {
    for (let n = 0; n < 12; n++) {
      const d = await (await api("/api/networks")).json();
      if (!d.pending) {
        list.replaceChildren();
        el("option", t("chooseNetwork"), list).value = "";
        for (const name of new Set(d.ssids.filter(Boolean)))
          el("option", name, list).value = name;
        list.hidden = list.options.length < 2;
        output.textContent = list.hidden ? t("noNetworks") : "";
        if (!list.hidden) list.focus();
        else ssid.focus();
        return;
      }
      await new Promise((r) => setTimeout(r, 500));
    }
    output.textContent = t("scanTimeout");
  } catch (e) {
    output.textContent = t("err") + " · " + e.message;
  } finally {
    button.disabled = false;
  }
}
let paired = false;
function showPairingNote() {
  const note = $("setup-note");
  note.hidden = false;
  const left = Math.max(0, Math.ceil((expiresAt - Date.now()) / 1000));
  note.textContent = paired ? t("pairDone") : !left ? t("expired") :
    Math.floor(left / 60) + ":" + String(left % 60).padStart(2, "0") + " · " + t("setupHint");
  if (!left || paired) $("forms").replaceChildren();
}
async function loadConfig(cfg) {
  cfg ??= await (await api("/api/config")).json();
  passwordSet = cfg.passwordSet;
  if (!pairing) {
    $("setup-note").hidden = passwordSet;
    $("setup-note").textContent = t("pairRequired");
  }

  const root = $("forms");
  root.replaceChildren();
  const panels = pairing ? [
    ["wifiSettings", "wifi", ["ssid", "wifiPass", "admin", "repeatPassword"]],
  ] : [
    ["wifiSettings", "wifi", ["ssid", "wifiPass"]],
    ["account", "person", ["admin", "repeatPassword"]],
    ["deviceSettings", "sliders", ["displayMode", "baud", "slave", "poll"]],
    ...(cfg.profiles ? [["profile", "sliders", ["profile"]]] : []),
    ["testModes", "sliders", ["simulationMode"]],
    ["MQTT", "sliders", ["broker", "mqttPort", "user", "mqttPass", "prefix", "discoveryPrefix", "model"]],
  ];
  for (const [name, symbol, fields] of panels) {
    const panel = el("details", null, root);
    panel.open = name === "wifiSettings";
    const summary = el("summary", null, panel);
    icon(symbol, summary);
    el("span", t(name), summary);
    const form = el("form", null, panel);
    const output = el("output");
    output.setAttribute("aria-live", "polite");
    for (const key of fields) {
      if (key === "profile") {
        const field = addField(form, key, cfg);
        el("small", t("profileHelp"), form);
        const experimental = el("small", t("experimentalProfile"), form);
        const note = el("small", t("readOnly"), form);
        const consent = el("label", null, form);
        consent.className = "advanced-toggle";
        const allow = el("input", null, consent);
        allow.type = "checkbox";
        allow.name = "allowUnverified";
        el("span", t("allowUnverified"), consent);
        field.onchange = () => {
          const id = Number(field.value);
          experimental.hidden = !(id >= cfg.experimentalFrom);
          const fallback = cfg.espHomeProfiles?.includes(id);
          consent.hidden = allow.disabled = !fallback || cfg.allowUnverified == null;
          allow.checked = false;
          note.hidden = !fallback && (cfg.writeProfiles ?? [2]).includes(id);
          note.textContent = t(fallback ? "espHomeLimits" : "readOnly");
        };
        field.onchange();
        allow.checked = !allow.disabled && !!cfg.allowUnverified;
        if (cfg.swapPower != null) {
          const label = el("label", null, form);
          label.className = "advanced-toggle";
          const swap = el("input", null, label);
          swap.type = "checkbox";
          swap.name = "swapPower";
          swap.checked = Boolean(cfg.swapPower);
          el("span", t("swapPower"), label);
          el("small", t("swapHelp"), form);
        }
        continue;
      }
      if (key === "admin") {
        el("small", t("passwordHint"), form);
        if (pairing && passwordSet) el("small", t("keepPassword"), form);
      }
      if (key !== "ssid") {
        addField(form, key, cfg);
        continue;
      }
      const row = el("div", null, form);
      row.className = "scan-row";
      const ssid = addField(row, key, cfg);
      const button = action(row, "search", "scan", "button");
      const list = el("select", null, form);
      list.hidden = true;
      list.setAttribute("aria-label", t("chooseNetwork"));
      list.onchange = () => {
        if (list.value) ssid.value = list.value;
      };
      button.onclick = () => scanNetworks(button, ssid, list, output);
    }
    if (!pairing && name === "wifiSettings") {
      const label = el("label", null, form);
      label.className = "advanced-toggle";
      const toggle = el("input", null, label);
      toggle.type = "checkbox";
      el("span", t("advanced"), label);
      const advanced = el("fieldset", null, form);
      advanced.hidden = advanced.disabled = true;
      for (const key of ["hostname", "ip", "gateway", "mask", "dns"])
        addField(advanced, key, cfg);
      toggle.onchange = () => {
        advanced.hidden = advanced.disabled = !toggle.checked;
      };
    }
    const bar = el("div", null, form);
    bar.className = "save-row";
    bar.append(output);
    const save = action(bar, "save", "save", "submit");
    if (pairing) save.append(" " + t("save"));
    form.onsubmit = async (e) => {
      e.preventDefault();
      save.disabled = true;
      try {
        const values = new FormData(form);
        const allow = form.elements.namedItem("allowUnverified");
        if (allow && !allow.disabled) values.set("allowUnverified", allow.checked ? "1" : "0");
        const swap = form.elements.namedItem("swapPower");
        if (swap) values.set("swapPower", swap.checked ? "1" : "0");
        const bytes = value => new TextEncoder().encode(value).length;
        if (values.has("admin")) {
          const password = values.get("admin");
          if (password !== values.get("repeatPassword")) throw Error(t("mismatch"));
          if (password && (bytes(password) < 8 || bytes(password) > 32 || password === "00000000"))
            throw Error(t("passwordHint"));
          values.delete("repeatPassword");
        }
        if (pairing) {
          const size = bytes(values.get("wifiPass"));
          if (bytes(values.get("ssid")) > 32 || (size && (size < 8 || size > 64)))
            throw Error(t("wifiInvalid"));
        }
        if (!await saveChange(pairing ? "/api/pair" : "/api/config", values, t(name))) return;
        for (const field of form.querySelectorAll('input[type="password"]')) field.value = "";
        output.textContent = t("saved");
        if (pairing) {
          paired = true;
          showPairingNote();
        }
      } catch (e) {
        output.textContent = t("err") + " · " + e.message;
      } finally {
        save.disabled = false;
      }
    };
  }
}
let historyUpdatedAt = -Infinity;
const trends = new Map();
function prepareTrends(head, rows) {
  trends.clear();
  if (!rows.length) return;
  const end = Number(rows.at(-1)[0]);
  const recent = rows.filter(row => Number(row[0]) >= end - 3600);
  for (const metric of ["grid_v", "pv_w", "battery_a_calc", "load_w"]) {
    const index = head.indexOf(metric);
    if (index < 0) continue;
    const points = recent.map(row => ({
      time: Number(row[0]),
      value: row[index] ? Number(row[index]) : NaN,
    }));
    const values = points.map(p => p.value).filter(Number.isFinite);
    if (!values.length) continue;
    const min = Math.min(...values), max = Math.max(...values);
    const line = new Path2D(), dots = new Path2D(), area = new Path2D();
    let lastX;
    let previous = -Infinity;
    for (const p of points) {
      if (!Number.isFinite(p.value)) {
        previous = -Infinity;
        continue;
      }
      const x = 2 + 476 * (p.time - end + 3600) / 3600;
      const y = max === min ? 55 : 88 - 76 * (p.value - min) / (max - min);
      if (p.time - previous > 90) {
        if (lastX != null) area.lineTo(lastX, 100);
        area.moveTo(x, 100);
        line.moveTo(x, y);
      } else line.lineTo(x, y);
      area.lineTo(x, y);
      lastX = x;
      dots.rect(x - 1, y - 1, 2, 2);
      previous = p.time;
    }
    area.lineTo(lastX, 100);
    trends.set(metric, {line, dots, area});
  }
}
function drawTrend(canvas) {
  const trend = trends.get(canvas.dataset.metric);
  const color = seriesColor(canvas.dataset.metric);
  canvas.parentElement.style.setProperty("--series", color);
  if (!trend) {
    canvas.hidden = true;
    return;
  }
  canvas.hidden = false;
  canvas.width = 480;
  canvas.height = 100;
  const ctx = canvas.getContext("2d");
  const fill = ctx.createLinearGradient(0, 0, 0, 100);
  fill.addColorStop(0, color + "88");
  fill.addColorStop(1, color + "08");
  ctx.fillStyle = fill;
  ctx.fill(trend.area);
  ctx.strokeStyle = ctx.fillStyle = color;
  ctx.lineWidth = 2;
  ctx.stroke(trend.line);
  ctx.fill(trend.dots);
}
function fail(e) {
  $("request-error").textContent = t("err") + " · " + e.message;
  $("request-error").hidden = false;
}
async function update() {
  if (busy) return;
  busy = true;
  try {
    try {
      state = await (
        await api("/api/state", { signal: AbortSignal.timeout(8000) })
      ).json();
    } catch (e) {
      if (state) {
        state.fresh = false;
        state.metrics = {};
        render();
      } else connectionStatus();
      throw e;
    }
    acceptClock(state);
    $("request-error").hidden = true;
    render();
    if (tab === "inverterSettings") {
      inverterData = await (await api("/api/inverter", {signal: AbortSignal.timeout(8000)})).json();
      renderInverter();
    }
    if (tab === "diagnostics") {
      const d = await (await api("/api/diagnostics")).json();
      $("diag").replaceChildren();
      for (const [k, v] of Object.entries(d)) pair($("diag"), k, v);
    }
    if (tab === "overview" && state.unix) {
      if (!historyBusy && performance.now() - historyUpdatedAt >= 60000) {
        refreshHistory().catch(fail);
      } else if (!historyBusy && !$("daily").hidden) {
        refreshDaily();
      }
    }
  } catch (e) {
    if (tab === "inverterSettings") {
      inverterData = null;
      renderInverter();
    }
    fail(e);
  } finally {
    busy = false;
  }
}
$("lang").onchange = (e) => {
  localStorage.lang = lang = e.target.value;
  translations();
  if (pairing && !paired && Date.now() < expiresAt) loadConfig({passwordSet}).catch(fail);
};
document.documentElement.classList.toggle(
  "dark",
  localStorage.theme !== "light",
);
$("theme").onclick = () => {
  localStorage.theme = document.documentElement.classList.toggle("dark")
    ? "dark"
    : "light";
  drawHistory();
  $("flow").querySelectorAll(".trend").forEach(drawTrend);
};
async function startDashboard() {
  const cfg = await (await api("/api/config")).json();
  $("request-error").hidden = true;
  passwordSet = cfg.passwordSet;
  pairing = !!cfg.pairing;
  if (pairing) {
    expiresAt = Date.now() + cfg.secondsLeft * 1000;
    translations();
    await loadConfig(cfg);
    setInterval(showPairingNote, 1000);
    return;
  }
  translations();
  setInterval(() => {
    if (document.visibilityState === "visible") update();
  }, 3000);
}
function connectDashboard() {
  startDashboard().catch(error => {
    fail(error);
    setTimeout(connectDashboard, 3000);
  });
}
connectDashboard();
