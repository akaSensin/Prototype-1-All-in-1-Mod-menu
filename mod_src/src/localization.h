#pragma once
#include "mod_state.h"
#include "arabic_ui.h"

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace Loc {

enum Language : int {
    LANG_EN = 0,
    LANG_AR = 1,
    LANG_RU = 2,
    LANG_DE = 3,
    LANG_ES = 4,
    LANG_HI = 5,
    LANG_PT = 6,
    LANG_COUNT = 7
};

inline std::string ReorderDevanagariShortI(const char* utf8) {
    std::vector<uint32_t> cps = ArabicUI::DecodeUtf8(utf8);
    if (cps.empty()) return "";
    // Visually move Devanagari short-i matra (U+093F) before its preceding consonant cluster
    for (size_t i = 1; i < cps.size(); ++i) {
        if (cps[i] == 0x093F) {
            size_t start = i - 1;
            while (start >= 2 && cps[start - 1] == 0x094D) {
                start -= 2;
            }
            uint32_t matra = cps[i];
            for (size_t j = i; j > start; --j) {
                cps[j] = cps[j - 1];
            }
            cps[start] = matra;
        }
    }
    std::string out;
    out.reserve(cps.size() * 3);
    for (uint32_t c : cps) ArabicUI::EncodeUtf8(c, out);
    return out;
}

using LangRow = std::array<const char*, LANG_COUNT>;

inline const std::unordered_map<std::string_view, LangRow>& GetTable() {
    static const std::unordered_map<std::string_view, LangRow> kTable = {
        // Tabs & Main Menu Categories
        { "Main Menu", {
            "Main Menu", u8"القائمة الرئيسية", u8"Главное меню", u8"Hauptmenü",
            u8"Menú principal", u8"मुख्य मेनू", u8"Menu Principal"
        }},
        { "Player & World", {
            "Player & World", u8"اللاعب والعالم", u8"Игрок и мир", u8"Spieler & Welt",
            u8"Jugador y mundo", u8"खिलाड़ी और दुनिया", u8"Jogador e Mundo"
        }},
        { "Player & Powers", {
            "Player & Powers", u8"اللاعب والقوى", u8"Игрок и силы", u8"Spieler & Kräfte",
            u8"Jugador y poderes", u8"खिलाड़ी और शक्तियां", u8"Jogador e Poderes"
        }},
        { "World & AI", {
            "World & AI", u8"العالم والذكاء الاصطناعي", u8"Мир и ИИ", u8"Welt & KI",
            u8"Mundo e IA", u8"दुनिया और एआई", u8"Mundo e IA"
        }},
        { "Remote Vehicle", {
            "Remote Vehicle", u8"المركبات عن بعد", u8"Удалённый транспорт", u8"Fern-Fahrzeug",
            u8"Vehículo remoto", u8"रिमोट वाहन", u8"Veículo Remoto"
        }},
        { "Camera & Photo", {
            "Camera & Photo", u8"الكاميرا والتصوير", u8"Камера и фото", u8"Kamera & Foto",
            u8"Cámara y foto", u8"कैमरा और फोटो", u8"Câmera e Foto"
        }},
        { "Time & Weather", {
            "Time & Weather", u8"الوقت والطقس", u8"Время и погода", u8"Zeit & Wetter",
            u8"Tiempo y clima", u8"समय और मौसम", u8"Tempo e Clima"
        }},
        { "TimeCycle Editor", {
            "TimeCycle Editor", u8"محرر الإضاءة", u8"Редактор TimeCycle", u8"TimeCycle-Editor",
            u8"Editor TimeCycle", u8"टाइमसाइकिल एडिटर", u8"Editor TimeCycle"
        }},
        { "Config & Language", {
            "Config & Language", u8"الإعدادات واللغة", u8"Настройки и язык", u8"Konfig & Sprache",
            u8"Config e idioma", u8"सेटिंग्स और भाषा", u8"Config e Idioma"
        }},
        { "UI & Settings", {
            "UI & Settings", u8"الواجهة والإعدادات", u8"Интерфейс и настройки", u8"UI & Einstellungen",
            u8"Interfaz y ajustes", u8"यूआई और सेटिंग्स", u8"Interface e Ajustes"
        }},
        { "Performance & FPS Fix", {
            "Performance & FPS Fix", u8"الأداء وحل الفريمات", u8"Производительность и FPS", u8"Leistung & FPS-Fix",
            u8"Rendimiento y FPS", u8"प्रदर्शन और एफपीएस फिक्स", u8"Desempenho e FPS"
        }},
        { "Update", {
            "Update", u8"التحديثات", u8"Обновления", u8"Updates",
            u8"Actualizar", u8"अपडेट", u8"Atualizações"
        }},
        { "Updates & Credits", {
            "Updates & Credits", u8"التحديثات والحقوق", u8"Обновления и автор", u8"Updates & Credits",
            u8"Actualizaciones y créditos", u8"अपडेट और क्रेडिट्स", u8"Atualizações e Créditos"
        }},

        // Language names
        { "English", {
            "English", "English", "English", "English", "English", "English", "English"
        }},
        { "Arabic (Egypt)", {
            "Arabic (Egypt)", u8"العربية (مصر)", u8"Арабский (Египет)", u8"Arabisch (Ägypten)",
            u8"Árabe (Egipto)", u8"अरबी (मिस्र)", u8"Árabe (Egito)"
        }},
        { "Russian", {
            "Russian", u8"الروسية", u8"Русский", u8"Russisch",
            u8"Ruso", u8"रूसी", u8"Russo"
        }},
        { "German", {
            "German", u8"الألمانية", u8"Немецкий", u8"Deutsch",
            u8"Alemán", u8"जर्मन", u8"Alemão"
        }},
        { "Spanish", {
            "Spanish", u8"الإسبانية", u8"Испанский", u8"Spanisch",
            u8"Español", u8"स्पेनिश", u8"Espanhol"
        }},
        { "Hindi (India)", {
            "Hindi (India)", u8"الهندية (الهند)", u8"Хинди (Индия)", u8"Hindi (Indien)",
            u8"Hindi (India)", u8"हिन्दी (भारत)", u8"Hindi (Índia)"
        }},
        { "Portuguese", {
            "Portuguese", u8"البرتغالية", u8"Португальский", u8"Portugiesisch",
            u8"Portugués", u8"पुर्तगाली", u8"Português"
        }},

        // UI & Theme Controls
        { "UI Style & Appearance", {
            "UI Style & Appearance", u8"شكل الواجهة والمظهر", u8"Стиль и внешний вид", u8"UI-Stil & Aussehen",
            u8"Estilo de interfaz", u8"यूआई शैली और रूप", u8"Estilo da Interface"
        }},
        { "UI Style", {
            "UI Style", u8"نوع الواجهة", u8"Стиль меню", u8"Menü-Stil",
            u8"Estilo de menú", u8"मेनू शैली", u8"Estilo do Menu"
        }},
        { "Trainer Sidebar (Default)", {
            "Trainer Sidebar (Default)", u8"القائمة الجانبية (افتراضي)", u8"Боковой трейнер (По умолч.)", u8"Trainer-Sidebar (Standard)",
            u8"Barra Trainer (Predet.)", u8"ट्रेनर साइडबार (डिफ़ॉल्ट)", u8"Barra Trainer (Padrão)"
        }},
        { "Classic Window", {
            "Classic Window", u8"الواجهة الكلاسيكية", u8"Классическое окно", u8"Klassisches Fenster",
            u8"Ventana clásica", u8"क्लासिक विंडो", u8"Janela Clássica"
        }},
        { "Switch to Trainer UI", {
            "Switch to Trainer UI", u8"القائمة الجانبية", u8"Боковой трейнер", u8"Trainer-UI",
            u8"Modo Trainer", u8"ट्रेनर यूआई", u8"Modo Trainer"
        }},
        { "Switch to Classic UI", {
            "Switch to Classic UI", u8"الواجهة الكلاسيكية", u8"Классический вид", u8"Klassische UI",
            u8"Modo clásico", u8"क्लासिक यूआई", u8"Modo Clássico"
        }},
        { "UI Scale", {
            "UI Scale", u8"حجم الواجهة", u8"Масштаб интерфейса", u8"UI-Skalierung",
            u8"Escala de interfaz", u8"यूआई स्केल", u8"Escala da Interface"
        }},
        { "Reset UI Scale", {
            "Reset UI Scale", u8"تصفير حجم الواجهة", u8"Сбросить масштаб", u8"Skalierung zurücksetzen",
            u8"Restablecer escala", u8"स्केल रीसेट करें", u8"Redefinir Escala"
        }},
        { "Font Color Preset", {
            "Font Color Preset", u8"لون الخط الجاهز", u8"Цвет шрифта", u8"Schriftfarbe",
            u8"Color de fuente", u8"फ़ॉन्ट रंग", u8"Cor da Fonte"
        }},
        { "Custom Font Color", {
            "Custom Font Color", u8"لون خط مخصص", u8"Свой цвет шрифта", u8"Eigene Schriftfarbe",
            u8"Color personalizado", u8"कस्टम फ़ॉन्ट रंग", u8"Cor Personalizada"
        }},
        { "Crisp White", {
            "Crisp White", u8"أبيض نقي", u8"Чистый белый", u8"Reinweiß",
            u8"Blanco nítido", u8"सफ़ेद", u8"Branco Puro"
        }},
        { "Prototype Crimson", {
            "Prototype Crimson", u8"أحمر Prototype", u8"Алый Prototype", u8"Prototype-Karmesin",
            u8"Carmesí Prototype", u8"प्रोटोटाइप लाल", u8"Carmesim Prototype"
        }},
        { "Amber Gold", {
            "Amber Gold", u8"ذهبي كهرماني", u8"Янтарное золото", u8"Bernsteingold",
            u8"Oro ámbar", u8"सुनहरा", u8"Ouro Âmbar"
        }},
        { "Tactical Green", {
            "Tactical Green", u8"أخضر تكتيكي", u8"Тактический зелёный", u8"Taktikgrün",
            u8"Verde táctico", u8"हरा", u8"Verde Tático"
        }},
        { "Ice Cyan", {
            "Ice Cyan", u8"سماوي ثلجي", u8"Ледяной голубой", u8"Eis-Cyan",
            u8"Cian hielo", u8"नीला", u8"Ciano Gelo"
        }},
        { "Silver Mist", {
            "Silver Mist", u8"فضي هادئ", u8"Серебристый", u8"Silbernebel",
            u8"Plata suave", u8"चांदी", u8"Prata Suave"
        }},
        { "Custom RGB", {
            "Custom RGB", u8"مخصص (RGB)", u8"Свой RGB", u8"Benutzerdef. RGB",
            u8"RGB personalizado", u8"कस्टम RGB", u8"RGB Personalizado"
        }},
        { "Language", {
            "Language", u8"اللغة", u8"Язык", u8"Sprache",
            u8"Idioma", u8"भाषा", u8"Idioma"
        }},
        { "Menu Language", {
            "Menu Language", u8"لغة القائمة", u8"Язык меню", u8"Menüsprache",
            u8"Idioma del menú", u8"मेनू भाषा", u8"Idioma do Menu"
        }},

        // Player & Powers
        { "Survivability & Powers", {
            "Survivability & Powers", u8"الصمود والقوى الخارقة", u8"Выживаемость и силы", u8"Überleben & Kräfte",
            u8"Supervivencia y poderes", u8"जीवन और शक्तियां", u8"Sobrevivência e Poderes"
        }},
        { "God Mode (Invulnerable + HUD Refill)", {
            "God Mode (Invulnerable + HUD Refill)", u8"وضع الخلود (لا تموت + ملء الشريط)", u8"Режим бога (Бессмертие + HP)", u8"Gottmodus (Unverwundbar + HP)",
            u8"Modo Dios (Invulnerable + Vida)", u8"गॉड मोड (अमरता + पूरा स्वास्थ्य)", u8"Modo Deus (Invulnerável + Vida)"
        }},
        { "God Mode", {
            "God Mode", u8"وضع الخلود", u8"Режим бога", u8"Gottmodus",
            u8"Modo Dios", u8"गॉड मोड", u8"Modo Deus"
        }},
        { "Infinite Critical Mass (Free Devastators)", {
            "Infinite Critical Mass (Free Devastators)", u8"طاقة قصوى لا نهائية (Devastators مجانا)", u8"Беск. крит. масса (Devastators)", u8"Unendl. Kritische Masse",
            u8"Masa crítica infinita", u8"असीमित क्रिटिकल मास", u8"Massa Crítica Infinita"
        }},
        { "Infinite Critical Mass", {
            "Infinite Critical Mass", u8"طاقة قصوى لا نهائية", u8"Беск. крит. масса", u8"Unendl. Krit. Masse",
            u8"Masa crítica infinita", u8"असीमित क्रिटिकल मास", u8"Massa Crítica Infinita"
        }},
        { "Instant Charged Attacks (No Hold Delay)", {
            "Instant Charged Attacks (No Hold Delay)", u8"شحن فوري للهجمات القوية (بدون تأخير ضغط)", u8"Мгновенный заряд атак", u8"Sofort geladene Angriffe",
            u8"Ataques cargados al instante", u8"तुरंत चार्ज हमले", u8"Ataques Carregados Instantâneos"
        }},
        { "Instant Charged Attacks", {
            "Instant Charged Attacks", u8"شحن فوري للهجمات", u8"Мгнов. заряд атак", u8"Sofort-Ladung",
            u8"Carga instantánea", u8"तुरंत चार्ज हमले", u8"Carga Instantânea"
        }},
        { "Movement & Combat Power", {
            "Movement & Combat Power", u8"قوة الحركة والضرب", u8"Движение и сила боя", u8"Bewegung & Kampfkraft",
            u8"Movimiento y combate", u8"गति और युद्ध शक्ति", u8"Movimento e Combate"
        }},
        { "Jump Height Multiplier", {
            "Jump Height Multiplier", u8"مضاعف ارتفاع القفز", u8"Множитель прыжка", u8"Sprunghöhe-Multiplikator",
            u8"Multiplicador de salto", u8"कूद ऊंचाई गुणक", u8"Multiplicador de Pulo"
        }},
        { "Reset##Jump", {
            "Reset##Jump", u8"تصفير##Jump", u8"Сброс##Jump", u8"Reset##Jump",
            u8"Reset##Jump", u8"रीसेट##Jump", u8"Resetar##Jump"
        }},
        { "Punch / Attack Power", {
            "Punch / Attack Power", u8"قوة الضرب والهجوم", u8"Сила удара / атаки", u8"Schlag- / Angriffskraft",
            u8"Poder de golpe / ataque", u8"मुक्का / हमला शक्ति", u8"Força de Soco / Ataque"
        }},
        { "Reset##Punch", {
            "Reset##Punch", u8"تصفير##Punch", u8"Сброс##Punch", u8"Reset##Punch",
            u8"Reset##Punch", u8"रीसेट##Punch", u8"Resetar##Punch"
        }},
        { "Reset Jump & Punch", {
            "Reset Jump & Punch", u8"تصفير النط والضرب", u8"Сбросить прыжок и удар", u8"Sprung & Schlag zurücksetzen",
            u8"Restablecer salto y golpe", u8"कूद और मुक्का रीसेट करें", u8"Redefinir Pulo e Soco"
        }},
        { "Weapons & Ammo", {
            "Weapons & Ammo", u8"الأسلحة والذخيرة", u8"Оружие и патроны", u8"Waffen & Munition",
            u8"Armas y munición", u8"हथियार और गोलियां", u8"Armas e Munição"
        }},
        { "Unlimited Ammo (Picked-Up Weapons & Vehicles)", {
            "Unlimited Ammo (Picked-Up Weapons & Vehicles)", u8"ذخيرة لا نهائية (تشتغل مع الأسلحة الملتقطة)", u8"Бесконечные патроны", u8"Unendlich Munition",
            u8"Munición ilimitada", u8"असीमित गोलियां", u8"Munição Ilimitada"
        }},
        { "Unlimited Ammo", {
            "Unlimited Ammo", u8"ذخيرة لا نهائية", u8"Беск. патроны", u8"Unendl. Munition",
            u8"Munición ilimitada", u8"असीमित गोलियां", u8"Munição Ilimitada"
        }},
        { "Live Player Status", {
            "Live Player Status", u8"حالة اللاعب", u8"Статус игрока", u8"Spielerstatus",
            u8"Estado del jugador", u8"खिलाड़ी की स्थिति", u8"Status do Jogador"
        }},
        { "Player Health", {
            "Player Health", u8"صحة اللاعب", u8"Здоровье игрока", u8"Spieler-Leben",
            u8"Salud del jugador", u8"खिलाड़ी का स्वास्थ्य", u8"Vida do Jogador"
        }},
        { "Player Health: Waiting for active gameplay...", {
            "Player Health: Waiting for active gameplay...", u8"صحة اللاعب: في انتظار بدء اللعب...", u8"Здоровье: ожидание игры...", u8"Leben: Warte auf Spielstart...",
            u8"Salud: esperando partida activa...", u8"स्वास्थ्य: गेम शुरू होने की प्रतीक्षा...", u8"Vida: aguardando jogo ativo..."
        }},

        // World & AI
        { "World & AI Controls", {
            "World & AI Controls", u8"التحكم في العالم والذكاء الاصطناعي", u8"Управление миром и ИИ", u8"Welt- & KI-Steuerung",
            u8"Controles de mundo e IA", u8"दुनिया और एआई नियंत्रण", u8"Controles de Mundo e IA"
        }},
        { "No Police / Military (Never Pursue)", {
            "No Police / Military (Never Pursue)", u8"منع الشرطة والجيش (محدش يطاردك)", u8"Без полиции и военных", u8"Keine Polizei / Militär",
            u8"Sin policía / militares", u8"कोई पुलिस / सेना नहीं", u8"Sem Polícia / Militares"
        }},
        { "No Police / Military", {
            "No Police / Military", u8"منع الشرطة والجيش", u8"Без полиции / военных", u8"Keine Polizei / Militär",
            u8"Sin policía / militares", u8"कोई पुलिस / सेना नहीं", u8"Sem Polícia / Militares"
        }},
        { "No Vehicles (Disable Traffic Spawns)", {
            "No Vehicles (Disable Traffic Spawns)", u8"إزالة المركبات (منع مرور العربيات)", u8"Убрать транспорт (трафик)", u8"Keine Fahrzeuge (Verkehr aus)",
            u8"Sin vehículos (sin tráfico)", u8"कोई वाहन नहीं (ट्रैफ़िक बंद)", u8"Sem Veículos (Sem Tráfego)"
        }},
        { "No Vehicles", {
            "No Vehicles", u8"إزالة المركبات", u8"Без транспорта", u8"Keine Fahrzeuge",
            u8"Sin vehículos", u8"कोई वाहन नहीं", u8"Sem Veículos"
        }},
        { "No NPCs (Disable Crowd / Pedestrians)", {
            "No NPCs (Disable Crowd / Pedestrians)", u8"إزالة الشخصيات (منع المشاة والناس)", u8"Убрать NPC и пешеходов", u8"Keine NPCs (Fußgänger aus)",
            u8"Sin NPCs (sin peatones)", u8"कोई एनपीसी नहीं", u8"Sem NPCs (Sem Pedestres)"
        }},
        { "No NPCs", {
            "No NPCs", u8"إزالة الشخصيات", u8"Без NPC", u8"Keine NPCs",
            u8"Sin NPCs", u8"कोई एनपीसी नहीं", u8"Sem NPCs"
        }},

        // Remote Vehicle
        { "Remote Vehicle Control (Cars & Tanks)", {
            "Remote Vehicle Control (Cars & Tanks)", u8"التحكم عن بعد في العربيات والدبابات", u8"Удалённое управление транспортом", u8"Fernsteuerung (Autos & Panzer)",
            u8"Control remoto de vehículos", u8"रिमोट वाहन नियंत्रण (कार और टैंक)", u8"Controle Remoto de Veículos"
        }},
        { "Stand near any car or tank and press F7 to drive it remotely (WASD drive, Shift boost, Space brake).", {
            "Stand near any car or tank and press F7 to drive it remotely (WASD drive, Shift boost, Space brake).",
            u8"اقف جنب أي عربية أو دبابة واضغط F7 عشان تسوقها عن بعد (WASD للقيادة، Shift سرعة، Space فرامل).",
            u8"Встаньте рядом с машиной/танком и нажмите F7 (WASD - езда, Shift - ускорение, Space - тормоз).",
            u8"Stelle dich neben ein Auto/Panzer und drücke F7 (WASD fahren, Shift Boost, Space Bremse).",
            u8"Acércate a un coche o tanque y pulsa F7 (WASD conducir, Shift turbo, Space freno).",
            u8"किसी कार या टैंक के पास खड़े होकर F7 दबाएं (WASD ड्राइव, Shift बूस्ट, Space ब्रेक)।",
            u8"Fique perto de um carro ou tanque e aperte F7 (WASD dirigir, Shift turbo, Space freio)."
        }},
        { "Release Vehicle [F7]", {
            "Release Vehicle [F7]", u8"سيب المركبة [F7]", u8"Отпустить транспорт [F7]", u8"Fahrzeug loslassen [F7]",
            u8"Soltar vehículo [F7]", u8"वाहन छोड़ें [F7]", u8"Soltar Veículo [F7]"
        }},
        { "Control Nearest Car / Tank [F7]", {
            "Control Nearest Car / Tank [F7]", u8"تحكم في أقرب عربية / دبابة [F7]", u8"Взять ближайшую машину/танк [F7]", u8"Nächstes Fahrzeug steuern [F7]",
            u8"Controlar vehículo cercano [F7]", u8"निकटतम कार / टैंक चलाएं [F7]", u8"Controlar Veículo Próximo [F7]"
        }},
        { "Follow Controlled Vehicle Camera", {
            "Follow Controlled Vehicle Camera", u8"الكاميرا تتابع المركبة", u8"Камера следует за транспортом", u8"Kamera folgt Fahrzeug",
            u8"Cámara sigue al vehículo", u8"कैमरा वाहन का पीछा करे", u8"Câmera Seguir Veículo"
        }},
        { "Max Drive Speed (m/s)", {
            "Max Drive Speed (m/s)", u8"أقصى سرعة قيادة (م/ث)", u8"Макс. скорость (м/с)", u8"Max. Geschwindigkeit (m/s)",
            u8"Velocidad máx. (m/s)", u8"अधिकतम गति (m/s)", u8"Velocidade Máx. (m/s)"
        }},
        { "Steering Turn Rate", {
            "Steering Turn Rate", u8"سرعة الدوران", u8"Скорость поворота", u8"Lenkgeschwindigkeit",
            u8"Velocidad de giro", u8"मोड़ने की गति", u8"Velocidade de Curva"
        }},

        // Camera & Photo
        { "Field of View (FOV)", {
            "Field of View (FOV)", u8"مجال الرؤية (FOV)", u8"Поле зрения (FOV)", u8"Sichtfeld (FOV)",
            u8"Campo de visión (FOV)", u8"दृश्य क्षेत्र (FOV)", u8"Campo de Visão (FOV)"
        }},
        { "Override Chase Camera FOV", {
            "Override Chase Camera FOV", u8"تعديل مجال الرؤية (FOV)", u8"Изменить FOV камеры", u8"Kamera-FOV überschreiben",
            u8"Cambiar FOV de cámara", u8"कैमरा FOV बदलें", u8"Alterar FOV da Câmera"
        }},
        { "FOV (Degrees)", {
            "FOV (Degrees)", u8"زاوية الرؤية", u8"FOV (градусы)", u8"FOV (Grad)",
            u8"FOV (Grados)", u8"FOV (डिग्री)", u8"FOV (Graus)"
        }},
        { "Current Engine FOV", {
            "Current Engine FOV", u8"زاوية المحرك الحالية", u8"Текущий FOV движка", u8"Aktuelles Engine-FOV",
            u8"FOV actual del motor", u8"वर्तमान इंजन FOV", u8"FOV Atual do Motor"
        }},
        { "Photo Mode (Freeze World + Free Camera)", {
            "Photo Mode (Freeze World + Free Camera)", u8"وضع التصوير (تجميد العالم + كاميرا حرة)", u8"Фоторежим (пауза + своб. камера)", u8"Fotomodus (Welt einfrieren)",
            u8"Modo Foto (Congelar + Cámara libre)", u8"फोटो मोड (फ्री कैमरा)", u8"Modo Foto (Congelar + Câmera Livre)"
        }},
        { "Enable Photo Mode (Freeze World)", {
            "Enable Photo Mode (Freeze World)", u8"تفعيل وضع التصوير (تجميد العالم)", u8"Включить фоторежим", u8"Fotomodus aktivieren",
            u8"Activar Modo Foto", u8"फोटो मोड चालू करें", u8"Ativar Modo Foto"
        }},
        { "Photo Mode", {
            "Photo Mode", u8"وضع التصوير", u8"Фоторежим", u8"Fotomodus",
            u8"Modo Foto", u8"फोटो मोड", u8"Modo Foto"
        }},
        { "Press any key (ESC to cancel)...", {
            "Press any key (ESC to cancel)...", u8"اضغط أي زر (ESC للإلغاء)...", u8"Нажмите клавишу (ESC - отмена)...", u8"Taste drücken (ESC abbrechen)...",
            u8"Pulsa una tecla (ESC cancelar)...", u8"कोई भी कुंजी दबाएं (ESC रद्द)...", u8"Pressione uma tecla (ESC cancela)..."
        }},
        { "Photo Mode Key", {
            "Photo Mode Key", u8"زر وضع التصوير", u8"Клавиша фоторежима", u8"Fotomodus-Taste",
            u8"Tecla Modo Foto", u8"फोटो मोड कुंजी", u8"Tecla Modo Foto"
        }},
        { "Click to Rebind", {
            "Click to Rebind", u8"اضغط للتغيير", u8"Нажмите для смены", u8"Klicken zum Ändern",
            u8"Clic para cambiar", u8"बदलने के लिए क्लिक करें", u8"Clique para Alterar"
        }},
        { "Reset F9", {
            "Reset F9", u8"إرجاع F9", u8"Сброс F9", u8"Reset F9",
            u8"Reset F9", u8"रीसेट F9", u8"Resetar F9"
        }},
        { "Hide Game HUD in Photo Mode", {
            "Hide Game HUD in Photo Mode", u8"إخفاء واجهة اللعبة في وضع التصوير", u8"Скрыть HUD в фоторежиме", u8"HUD im Fotomodus ausblenden",
            u8"Ocultar HUD en Modo Foto", u8"फोटो मोड में HUD छिपाएं", u8"Ocultar HUD no Modo Foto"
        }},
        { "Camera Fly Speed", {
            "Camera Fly Speed", u8"سرعة حركة الكاميرا", u8"Скорость полёта камеры", u8"Kamera-Fluggeschwindigkeit",
            u8"Velocidad de cámara", u8"कैमरा उड़ान गति", u8"Velocidade da Câmera"
        }},
        { "Capture Clean PNG Screenshot (F8)", {
            "Capture Clean PNG Screenshot (F8)", u8"التقاط صورة PNG نقية (F8)", u8"Сделать PNG скриншот (F8)", u8"PNG-Screenshot aufnehmen (F8)",
            u8"Capturar PNG limpio (F8)", u8"PNG स्क्रीनशॉट लें (F8)", u8"Capturar PNG Limpo (F8)"
        }},
        { "Hide Menu for Screenshot (Press INSERT to Reopen)", {
            "Hide Menu for Screenshot (Press INSERT to Reopen)", u8"إخفاء القائمة للتصوير (اضغط INSERT للعودة)", u8"Скрыть меню (INSERT - вернуть)", u8"Menü ausblenden (INSERT öffnen)",
            u8"Ocultar menú (INSERT para abrir)", u8"मेनू छिपाएं (INSERT से खोलें)", u8"Ocultar Menu (INSERT p/ abrir)"
        }},
        { "Controls: W/A/S/D move, E/Q up/down, Right-Mouse Drag or Arrows look, F8 save .png to Screenshots\\.", {
            "Controls: W/A/S/D move, E/Q up/down, Right-Mouse Drag or Arrows look, F8 save .png to Screenshots\\.",
            u8"التحكم: W/A/S/D حركة، E/Q فوق وتحت، كليك يمين أو الأسهم للنظر، F8 لحفظ صورة PNG في مجلد Screenshots.",
            u8"Управление: WASD - движение, E/Q - вверх/вниз, ПКМ или стрелки - обзор, F8 - сохранить PNG.",
            u8"Steuerung: WASD bewegen, E/Q hoch/runter, Rechtsklick/Pfeile schauen, F8 PNG speichern.",
            u8"Controles: WASD mover, E/Q subir/bajar, Clic der. o flechas mirar, F8 guardar PNG.",
            u8"नियंत्रण: WASD चलें, E/Q ऊपर/नीचे, राइट-क्लिक या तीर से देखें, F8 से PNG सेव करें।",
            u8"Controles: WASD mover, E/Q subir/descer, Botão dir. ou setas olhar, F8 salvar PNG."
        }},
        { "FPS Camera (First-Person Mode)", {
            "FPS Camera (First-Person Mode)", u8"كاميرا المنظور الأول (FPS)", u8"Камера от 1-го лица (FPS)", u8"Ego-Perspektive (FPS)",
            u8"Cámara primera persona (FPS)", u8"फर्स्ट-पर्सन कैमरा (FPS)", u8"Câmera 1ª Pessoa (FPS)"
        }},
        { "Hide Player Body in FPS Mode", {
            "Hide Player Body in FPS Mode", u8"إخفاء جسم اللاعب في المنظور الأول", u8"Скрыть тело в режиме FPS", u8"Körper im FPS-Modus ausblenden",
            u8"Ocultar cuerpo en modo FPS", u8"FPS में शरीर छिपाएं", u8"Ocultar Corpo no Modo FPS"
        }},
        { "FPS Eye Height", {
            "FPS Eye Height", u8"ارتفاع العين", u8"Высота глаз FPS", u8"FPS-Augenhöhe",
            u8"Altura de ojos FPS", u8"FPS आंख की ऊंचाई", u8"Altura dos Olhos FPS"
        }},
        { "FPS Forward Offset", {
            "FPS Forward Offset", u8"الإزاحة للأمام", u8"Смещение вперёд FPS", u8"FPS-Vorwärtsversatz",
            u8"Desplazamiento FPS", u8"FPS आगे का ऑफ़सेट", u8"Deslocamento Frontal FPS"
        }},
        { "Apply Recommended First-Person Preset (85 deg FOV)", {
            "Apply Recommended First-Person Preset (85 deg FOV)", u8"تطبيق إعداد المنظور الأول الموصى به (85 FOV)", u8"Применить пресет FPS (85 FOV)", u8"Empfohlenes FPS-Preset (85 FOV)",
            u8"Aplicar ajuste FPS recomendado (85 FOV)", u8"अनुशंसित FPS प्रीसेट (85 FOV)", u8"Aplicar Preset FPS (85 FOV)"
        }},
        { "Camera Angle & Framing (3rd-Person)", {
            "Camera Angle & Framing (3rd-Person)", u8"زوايا الكاميرا (المنظور الثالث)", u8"Угол камеры (3-е лицо)", u8"Kamerawinkel (3. Person)",
            u8"Ángulo de cámara (3ª persona)", u8"कैमरा कोण (थर्ड-पर्सन)", u8"Ângulo da Câmera (3ª Pessoa)"
        }},
        { "Override Camera Angle & Distance", {
            "Override Camera Angle & Distance", u8"تعديل زاوية وبعد الكاميرا", u8"Изменить угол и дистанцию", u8"Kamerawinkel überschreiben",
            u8"Cambiar ángulo y distancia", u8"कैमरा कोण और दूरी बदलें", u8"Alterar Ângulo e Distância"
        }},
        { "Pitch Angle Offset", {
            "Pitch Angle Offset", u8"زاوية الميل الرأسي", u8"Наклон камеры (Pitch)", u8"Neigungswinkel (Pitch)",
            u8"Inclinación (Pitch)", u8"पिच कोण", u8"Inclinação (Pitch)"
        }},
        { "Yaw Angle Offset", {
            "Yaw Angle Offset", u8"زاوية الدوران الأفقي", u8"Поворот камеры (Yaw)", u8"Drehwinkel (Yaw)",
            u8"Rotación (Yaw)", u8"यॉ कोण", u8"Rotação (Yaw)"
        }},
        { "Camera Distance", {
            "Camera Distance", u8"بعد الكاميرا", u8"Дистанция камеры", u8"Kameraabstand",
            u8"Distancia de cámara", u8"कैमरा दूरी", u8"Distância da Câmera"
        }},
        { "Max Camera Height", {
            "Max Camera Height", u8"أقصى ارتفاع للكاميرا", u8"Макс. высота камеры", u8"Max. Kamerahöhe",
            u8"Altura máx. cámara", u8"अधिकतम कैमरा ऊंचाई", u8"Altura Máx. Câmera"
        }},
        { "Avatar Offset (X / Y / Z)", {
            "Avatar Offset (X / Y / Z)", u8"إزاحة الشخصية (X / Y / Z)", u8"Смещение персонажа (X/Y/Z)", u8"Avatar-Versatz (X/Y/Z)",
            u8"Desplazamiento (X/Y/Z)", u8"अवतार ऑफ़सेट (X/Y/Z)", u8"Deslocamento Avatar (X/Y/Z)"
        }},
        { "Reset Camera & FOV Defaults", {
            "Reset Camera & FOV Defaults", u8"إعادة ضبط الكاميرا ومجال الرؤية", u8"Сбросить камеру и FOV", u8"Kamera & FOV zurücksetzen",
            u8"Restablecer cámara y FOV", u8"कैमरा और FOV रीसेट करें", u8"Redefinir Câmera e FOV"
        }},

        // Time & Weather
        { "Time of Day", {
            "Time of Day", u8"الوقت في اليوم", u8"Время суток", u8"Tageszeit",
            u8"Hora del día", u8"दिन का समय", u8"Hora do Dia"
        }},
        { "Override Time of Day", {
            "Override Time of Day", u8"تغيير وقت اليوم", u8"Изменить время суток", u8"Tageszeit überschreiben",
            u8"Cambiar hora del día", u8"दिन का समय बदलें", u8"Alterar Hora do Dia"
        }},
        { "Hour of Day", {
            "Hour of Day", u8"الساعة", u8"Час дня", u8"Stunde",
            u8"Hora", u8"घंटा", u8"Hora"
        }},
        { "Freeze Time", {
            "Freeze Time", u8"تجميد الوقت", u8"Заморозить время", u8"Zeit einfrieren",
            u8"Congelar tiempo", u8"समय रोकें", u8"Congelar Tempo"
        }},
        { "Time Speed Multiplier", {
            "Time Speed Multiplier", u8"سرعة مرور الوقت", u8"Скорость времени", u8"Zeitgeschwindigkeit",
            u8"Velocidad del tiempo", u8"समय की गति", u8"Velocidade do Tempo"
        }},
        { "Dawn (06:00)", {
            "Dawn (06:00)", u8"الفجر (06:00)", u8"Рассвет (06:00)", u8"Morgen (06:00)",
            u8"Amanecer (06:00)", u8"सुबह (06:00)", u8"Amanhecer (06:00)"
        }},
        { "Noon (12:00)", {
            "Noon (12:00)", u8"الضهر (12:00)", u8"Полдень (12:00)", u8"Mittag (12:00)",
            u8"Mediodía (12:00)", u8"दोपहर (12:00)", u8"Meio-dia (12:00)"
        }},
        { "Sunset (18:30)", {
            "Sunset (18:30)", u8"الغروب (18:30)", u8"Закат (18:30)", u8"Abend (18:30)",
            u8"Atardecer (18:30)", u8"शाम (18:30)", u8"Pôr do Sol (18:30)"
        }},
        { "Night (23:00)", {
            "Night (23:00)", u8"الليل (23:00)", u8"Ночь (23:00)", u8"Nacht (23:00)",
            u8"Noche (23:00)", u8"रात (23:00)", u8"Noite (23:00)"
        }},
        { "Time Manager Status", {
            "Time Manager Status", u8"حالة إدارة الوقت", u8"Статус времени", u8"Zeitmanager-Status",
            u8"Estado del tiempo", u8"समय प्रबंधक स्थिति", u8"Status do Tempo"
        }},
        { "Engine Clock", {
            "Engine Clock", u8"ساعة المحرك", u8"Часы движка", u8"Engine-Uhr",
            u8"Reloj del motor", u8"इंजन घड़ी", u8"Relógio do Motor"
        }},
        { "TimeOfDayManager not active yet.", {
            "TimeOfDayManager not active yet.", u8"مدير الوقت مش شغال لسه.", u8"TimeOfDayManager ещё не активен.", u8"TimeOfDayManager noch inaktiv.",
            u8"TimeOfDayManager aún inactivo.", u8"TimeOfDayManager अभी सक्रिय नहीं है।", u8"TimeOfDayManager ainda inativo."
        }},

        // TimeCycle Editor
        { "Enable Live TimeCycle Editor", {
            "Enable Live TimeCycle Editor", u8"تفعيل محرر الإضاءة والطقس (TimeCycle)", u8"Включить редактор TimeCycle", u8"Live-TimeCycle aktivieren",
            u8"Activar Editor TimeCycle", u8"लाइव टाइमसाइकिल चालू करें", u8"Ativar Editor TimeCycle"
        }},
        { "Capture Current Game Values", {
            "Capture Current Game Values", u8"سحب القيم الحالية من اللعبة", u8"Захватить текущие значения", u8"Aktuelle Spielwerte erfassen",
            u8"Capturar valores actuales", u8"वर्तमान गेम मान लें", u8"Capturar Valores Atuais"
        }},
        { "Sun, Sky & Reflections", {
            "Sun, Sky & Reflections", u8"الشمس والسماء والانعكاسات", u8"Солнце, небо и отражения", u8"Sonne, Himmel & Reflexionen",
            u8"Sol, cielo y reflejos", u8"सूर्य, आकाश और प्रतिबिंब", u8"Sol, Céu e Reflexos"
        }},
        { "Override Sky & Sun", {
            "Override Sky & Sun", u8"تعديل السماء والشمس", u8"Изменить небо и солнце", u8"Himmel & Sonne ändern",
            u8"Cambiar cielo y sol", u8"आकाश और सूर्य बदलें", u8"Alterar Céu e Sol"
        }},
        { "Sun Disc Colour", {
            "Sun Disc Colour", u8"لون قرص الشمس", u8"Цвет диска солнца", u8"Sonnenscheiben-Farbe",
            u8"Color disco solar", u8"सूर्य का रंग", u8"Cor do Disco Solar"
        }},
        { "Sky Colour", {
            "Sky Colour", u8"لون السماء", u8"Цвет неба", u8"Himmelsfarbe",
            u8"Color del cielo", u8"आकाश का रंग", u8"Cor do Céu"
        }},
        { "Horizon Colour", {
            "Horizon Colour", u8"لون الأفق", u8"Цвет горизонта", u8"Horizontfarbe",
            u8"Color del horizonte", u8"क्षितिज का रंग", u8"Cor do Horizonte"
        }},
        { "Decay Colour", {
            "Decay Colour", u8"لون التلاشي", u8"Цвет затухания", u8"Verblassungsfarbe",
            u8"Color de atenuación", u8"धुंधला रंग", u8"Cor de Decaimento"
        }},
        { "Sun Size", {
            "Sun Size", u8"حجم الشمس", u8"Размер солнца", u8"Sonnengröße",
            u8"Tamaño del sol", u8"सूर्य का आकार", u8"Tamanho do Sol"
        }},
        { "Sun Strength", {
            "Sun Strength", u8"شدة الشمس", u8"Яркость солнца", u8"Sonnenstärke",
            u8"Intensidad solar", u8"सूर्य की तीव्रता", u8"Força do Sol"
        }},
        { "Sun Glow Size", {
            "Sun Glow Size", u8"حجم وهج الشمس", u8"Размер свечения", u8"Sonnenglanz-Größe",
            u8"Tamaño del brillo solar", u8"सूर्य चमक आकार", u8"Tamanho do Brilho"
        }},
        { "Sun Glow Strength", {
            "Sun Glow Strength", u8"شدة وهج الشمس", u8"Сила свечения", u8"Sonnenglanz-Stärke",
            u8"Fuerza del brillo solar", u8"सूर्य चमक तीव्रता", u8"Força do Brilho"
        }},
        { "Horizon Size", {
            "Horizon Size", u8"حجم الأفق", u8"Размер горизонта", u8"Horizontgröße",
            u8"Tamaño del horizonte", u8"क्षितिज आकार", u8"Tamanho do Horizonte"
        }},
        { "Star Strength", {
            "Star Strength", u8"شدة النجوم", u8"Яркость звёзд", u8"Sternenstärke",
            u8"Brillo de estrellas", u8"तारों की चमक", u8"Brilho das Estrelas"
        }},
        { "Override Directional Light & Reflections", {
            "Override Directional Light & Reflections", u8"تعديل الإضاءة الرئيسية والانعكاسات", u8"Изменить свет и отражения", u8"Licht & Reflexionen ändern",
            u8"Cambiar luz y reflejos", u8"प्रकाश और प्रतिबिंब बदलें", u8"Alterar Luz e Reflexos"
        }},
        { "Key Sun Light Colour", {
            "Key Sun Light Colour", u8"لون ضوء الشمس الرئيسي", u8"Цвет основного света", u8"Hauptlichtfarbe",
            u8"Color de luz solar", u8"मुख्य सूर्य प्रकाश रंग", u8"Cor da Luz Solar"
        }},
        { "Sun Direction (Euler)", {
            "Sun Direction (Euler)", u8"اتجاه الشمس", u8"Направление солнца", u8"Sonnenrichtung",
            u8"Dirección del sol", u8"सूर्य की दिशा", u8"Direção do Sol"
        }},
        { "Reflection / Specular Intensity", {
            "Reflection / Specular Intensity", u8"شدة الانعكاسات واللمعان", u8"Сила отражений", u8"Reflexionsstärke",
            u8"Intensidad de reflejos", u8"प्रतिबिंब तीव्रता", u8"Intensidade de Reflexos"
        }},
        { "Prop Light Intensity", {
            "Prop Light Intensity", u8"شدة إضاءة الأجسام", u8"Освещение объектов", u8"Objektlicht-Stärke",
            u8"Luz en objetos", u8"वस्तु प्रकाश तीव्रता", u8"Luz em Objetos"
        }},
        { "Shadow Intensity", {
            "Shadow Intensity", u8"شدة الظلال", u8"Сила теней", u8"Schattenstärke",
            u8"Intensidad de sombras", u8"छाया तीव्रता", u8"Intensidade de Sombras"
        }},
        { "Atmosphere, Fog & Ambient Hemisphere", {
            "Atmosphere, Fog & Ambient Hemisphere", u8"الضباب والإضاءة المحيطة", u8"Атмосфера, туман и окружение", u8"Atmosphäre, Nebel & Umgebungslicht",
            u8"Atmósfera, niebla y ambiente", u8"वातावरण और कोहरा", u8"Atmosfera, Névoa e Ambiente"
        }},
        { "Fog Colour", {
            "Fog Colour", u8"لون الضباب", u8"Цвет тумана", u8"Nebelfarbe",
            u8"Color de niebla", u8"कोहरे का रंग", u8"Cor da Névoa"
        }},
        { "Fog Density", {
            "Fog Density", u8"كثافة الضباب", u8"Плотность тумана", u8"Nebeldichte",
            u8"Densidad de niebla", u8"कोहरे का घनत्व", u8"Densidade da Névoa"
        }},
        { "Fog Max Density", {
            "Fog Max Density", u8"أقصى كثافة للضباب", u8"Макс. плотность тумана", u8"Max. Nebeldichte",
            u8"Densidad máx. niebla", u8"अधिकतम कोहरा घनत्व", u8"Densidade Máx. Névoa"
        }},
        { "Fog Half Height", {
            "Fog Half Height", u8"ارتفاع الضباب", u8"Высота тумана", u8"Nebelhöhe",
            u8"Altura de niebla", u8"कोहरे की ऊंचाई", u8"Altura da Névoa"
        }},
        { "Scatter Density", {
            "Scatter Density", u8"كثافة التشتت", u8"Плотность рассеивания", u8"Streudichte",
            u8"Densidad de dispersión", u8"प्रकीर्णन घनत्व", u8"Densidade de Dispersão"
        }},
        { "Scatter Distance", {
            "Scatter Distance", u8"مسافة التشتت", u8"Дальность рассеивания", u8"Streudistanz",
            u8"Distancia de dispersión", u8"प्रकीर्णन दूरी", u8"Distância de Dispersão"
        }},
        { "Override Global Ambient Rig", {
            "Override Global Ambient Rig", u8"تعديل الإضاءة المحيطة العامة", u8"Изменить общее освещение", u8"Globales Umgebungslicht",
            u8"Cambiar luz ambiental", u8"वैश्विक परिवेश प्रकाश बदलें", u8"Alterar Luz Ambiente"
        }},
        { "Hemisphere Upper (Sky Ambient)", {
            "Hemisphere Upper (Sky Ambient)", u8"إضاءة السماء العلوية", u8"Верхний свет (небо)", u8"Oberes Licht (Himmel)",
            u8"Luz superior (cielo)", u8"ऊपरी आकाश प्रकाश", u8"Luz Superior (Céu)"
        }},
        { "Hemisphere Lower (Ground Bounce)", {
            "Hemisphere Lower (Ground Bounce)", u8"انعكاس الأرض السفلي", u8"Нижний свет (земля)", u8"Unteres Licht (Boden)",
            u8"Luz inferior (suelo)", u8"निचला भूमि प्रकाश", u8"Luz Inferior (Chão)"
        }},
        { "Clear Colour", {
            "Clear Colour", u8"لون الخلفية", u8"Цвет фона", u8"Hintergrundfarbe",
            u8"Color de fondo", u8"बैकग्राउंड रंग", u8"Cor de Fundo"
        }},
        { "Midground Colour", {
            "Midground Colour", u8"لون المنتصف", u8"Цвет среднего плана", u8"Mittelgrund-Farbe",
            u8"Color plano medio", u8"मध्य रंग", u8"Cor Intermediária"
        }},
        { "Desaturation Start Dist", {
            "Desaturation Start Dist", u8"مسافة بدء بهتان الألوان", u8"Дистанция обесцвечивания", u8"Entsättigung Startdistanz",
            u8"Inicio desaturación", u8"डीसैचुरेशन दूरी", u8"Início Dessaturação"
        }},
        { "Desaturation Range", {
            "Desaturation Range", u8"مدى بهتان الألوان", u8"Диапазон обесцвечивания", u8"Entsättigungs-Bereich",
            u8"Rango desaturación", u8"डीसैचुरेशन सीमा", u8"Alcance Dessaturação"
        }},
        { "Desaturation Min", {
            "Desaturation Min", u8"أقل بهتان", u8"Мин. обесцвечивание", u8"Min. Entsättigung",
            u8"Mín. desaturación", u8"न्यूनतम डीसैचुरेशन", u8"Mín. Dessaturação"
        }},
        { "Clouds", {
            "Clouds", u8"السحب", u8"Облака", u8"Wolken",
            u8"Nubes", u8"बादल", u8"Nuvens"
        }},
        { "Override Cloud Colours", {
            "Override Cloud Colours", u8"تعديل ألوان السحب", u8"Изменить цвет облаков", u8"Wolkenfarben ändern",
            u8"Cambiar color de nubes", u8"बादलों का रंग बदलें", u8"Alterar Cores das Nuvens"
        }},
        { "Cloud Low Colour", {
            "Cloud Low Colour", u8"لون السحب السفلي", u8"Цвет нижних облаков", u8"Untere Wolkenfarbe",
            u8"Color nubes bajas", u8"निचले बादल का रंग", u8"Cor Nuvens Baixas"
        }},
        { "Cloud High Colour", {
            "Cloud High Colour", u8"لون السحب العلوي", u8"Цвет верхних облаков", u8"Obere Wolkenfarbe",
            u8"Color nubes altas", u8"ऊपरी बादल का रंग", u8"Cor Nuvens Altas"
        }},
        { "Cloud Sun Tint", {
            "Cloud Sun Tint", u8"لون شمس السحب", u8"Солнечный оттенок облаков", u8"Sonnen-Wolkenfarbe",
            u8"Tinte solar en nubes", u8"बादल सूर्य रंग", u8"Tom Solar nas Nuvens"
        }},
        { "Cloud Low Opacity", {
            "Cloud Low Opacity", u8"شفافية السحب السفلي", u8"Плотность нижн. облаков", u8"Deckkraft untere Wolken",
            u8"Opacidad nubes bajas", u8"निचले बादल पारदर्शिता", u8"Opacidade Nuvens Baixas"
        }},
        { "Cloud High Opacity", {
            "Cloud High Opacity", u8"شفافية السحب العلوي", u8"Плотность верхн. облаков", u8"Deckkraft obere Wolken",
            u8"Opacidad nubes altas", u8"ऊपरी बादल पारदर्शिता", u8"Opacidade Nuvens Altas"
        }},
        { "Post-Processing (Bloom, Tonemap, Color Grade & Grain)", {
            "Post-Processing (Bloom, Tonemap, Color Grade & Grain)", u8"المؤثرات البصرية والألوان", u8"Постобработка (Bloom, цвет)", u8"Post-FX (Bloom, Tonemap, Farbe)",
            u8"Postprocesado (Bloom, color)", u8"पोस्ट-प्रोसेसिंग (ब्लूम और रंग)", u8"Pós-Processamento (Bloom, Cor)"
        }},
        { "Post-Processing", {
            "Post-Processing", u8"المؤثرات البصرية", u8"Постобработка", u8"Post-Processing",
            u8"Postprocesado", u8"पोस्ट-प्रोसेसिंग", u8"Pós-Processamento"
        }},
        { "Override Post-FX Rig", {
            "Override Post-FX Rig", u8"تعديل المؤثرات البصرية", u8"Изменить постобработку", u8"Post-FX überschreiben",
            u8"Cambiar Post-FX", u8"पोस्ट-एफएक्स बदलें", u8"Alterar Pós-FX"
        }},
        { "Bloom Strength", {
            "Bloom Strength", u8"شدة التوهج (Bloom)", u8"Сила Bloom", u8"Bloom-Stärke",
            u8"Fuerza de Bloom", u8"ब्लूम तीव्रता", u8"Força do Bloom"
        }},
        { "Backbuffer Strength", {
            "Backbuffer Strength", u8"شدة الخلفية", u8"Сила буфера кадра", u8"Backbuffer-Stärke",
            u8"Fuerza Backbuffer", u8"बैकबफर तीव्रता", u8"Força Backbuffer"
        }},
        { "Bloom Cutoff", {
            "Bloom Cutoff", u8"حد التوهج", u8"Порог Bloom", u8"Bloom-Schwelle",
            u8"Corte de Bloom", u8"ब्लूम कटऑफ़", u8"Corte do Bloom"
        }},
        { "Bloom Power", {
            "Bloom Power", u8"قوة التوهج", u8"Мощность Bloom", u8"Bloom-Kraft",
            u8"Potencia de Bloom", u8"ब्लूम शक्ति", u8"Potência do Bloom"
        }},
        { "Bloom Brightness", {
            "Bloom Brightness", u8"سطوع التوهج", u8"Яркость Bloom", u8"Bloom-Helligkeit",
            u8"Brillo de Bloom", u8"ब्लूम चमक", u8"Brilho do Bloom"
        }},
        { "Bloom Contrast", {
            "Bloom Contrast", u8"تباين التوهج", u8"Контраст Bloom", u8"Bloom-Kontrast",
            u8"Contraste de Bloom", u8"ब्लूम कंट्रास्ट", u8"Contraste do Bloom"
        }},
        { "Bloom Saturation", {
            "Bloom Saturation", u8"تشبع التوهج", u8"Насыщенность Bloom", u8"Bloom-Sättigung",
            u8"Saturación de Bloom", u8"ब्लूम संतृप्ति", u8"Saturação do Bloom"
        }},
        { "Bloom Hue", {
            "Bloom Hue", u8"درجة لون التوهج", u8"Оттенок Bloom", u8"Bloom-Farbton",
            u8"Tono de Bloom", u8"ब्लूम रंगत", u8"Matiz do Bloom"
        }},
        { "Bloom Midpoint", {
            "Bloom Midpoint", u8"نقطة منتصف التوهج", u8"Середина Bloom", u8"Bloom-Mittelpunkt",
            u8"Punto medio Bloom", u8"ब्लूम मध्यबिंदु", u8"Meio do Bloom"
        }},
        { "Bloom Tint", {
            "Bloom Tint", u8"صبغة التوهج", u8"Оттенок свечения", u8"Bloom-Tönung",
            u8"Tinte de Bloom", u8"ब्लूम टिंट", u8"Tom do Bloom"
        }},
        { "Tonemap Exposure", {
            "Tonemap Exposure", u8"التعرض (Exposure)", u8"Экспозиция", u8"Belichtung (Exposure)",
            u8"Exposición", u8"एक्सपोज़र", u8"Exposição"
        }},
        { "Tonemap Avg Luminance", {
            "Tonemap Avg Luminance", u8"متوسط الإضاءة", u8"Средняя яркость", u8"Durchschn. Helligkeit",
            u8"Luminancia media", u8"औसत चमक", u8"Luminância Média"
        }},
        { "Tonemap Adapt Rate", {
            "Tonemap Adapt Rate", u8"سرعة تكيف العين", u8"Скорость адаптации", u8"Anpassungsrate",
            u8"Velocidad adaptación", u8"अनुकूलन दर", u8"Taxa de Adaptação"
        }},
        { "Tonemap Min", {
            "Tonemap Min", u8"أقل سطوع", u8"Мин. яркость", u8"Min. Tonemap",
            u8"Mín. Tonemap", u8"न्यूनतम टोनमैप", u8"Mín. Tonemap"
        }},
        { "Tonemap Max", {
            "Tonemap Max", u8"أقصى سطوع", u8"Макс. яркость", u8"Max. Tonemap",
            u8"Máx. Tonemap", u8"अधिकतम टोनमैप", u8"Máx. Tonemap"
        }},
        { "Screen Brightness", {
            "Screen Brightness", u8"سطوع الشاشة", u8"Яркость экрана", u8"Bildschirmhelligkeit",
            u8"Brillo de pantalla", u8"स्क्रीन चमक", u8"Brilho da Tela"
        }},
        { "Screen Contrast", {
            "Screen Contrast", u8"تباين الشاشة", u8"Контраст экрана", u8"Bildschirmkontrast",
            u8"Contraste de pantalla", u8"स्क्रीन कंट्रास्ट", u8"Contraste da Tela"
        }},
        { "Screen Midpoint", {
            "Screen Midpoint", u8"منتصف الألوان", u8"Средний тон", u8"Mittelpunkt",
            u8"Punto medio", u8"मध्यबिंदु", u8"Ponto Médio"
        }},
        { "Screen Saturation", {
            "Screen Saturation", u8"تشبع الألوان", u8"Насыщенность экрана", u8"Farbsättigung",
            u8"Saturación de pantalla", u8"स्क्रीन संतृप्ति", u8"Saturação da Tela"
        }},
        { "Screen Hue Shift", {
            "Screen Hue Shift", u8"تدوير الألوان", u8"Сдвиг оттенка", u8"Farbtonverschiebung",
            u8"Cambio de tono", u8"रंग बदलाव", u8"Desvio de Matiz"
        }},
        { "Screen Colour Tint", {
            "Screen Colour Tint", u8"صبغة الشاشة", u8"Цветовой оттенок", u8"Bildschirmtönung",
            u8"Tinte de pantalla", u8"स्क्रीन टिंट", u8"Tom da Tela"
        }},
        { "Film Grain Intensity", {
            "Film Grain Intensity", u8"شدة تحبب الفيلم", u8"Зернистость плёнки", u8"Filmkorn-Stärke",
            u8"Grano de película", u8"फिल्म ग्रेन", u8"Granulação de Filme"
        }},
        { "Reset Bloom Tint", {
            "Reset Bloom Tint", u8"تصفير لون التوهج", u8"Сбросить оттенок Bloom", u8"Bloom-Tönung zurücksetzen",
            u8"Restablecer tinte Bloom", u8"ब्लूम टिंट रीसेट करें", u8"Redefinir Tom do Bloom"
        }},
        { "Reset Screen Colour Tint", {
            "Reset Screen Colour Tint", u8"تصفير لون الشاشة", u8"Сбросить оттенок экрана", u8"Bildschirmtönung zurücksetzen",
            u8"Restablecer tinte pantalla", u8"स्क्रीन टिंट रीसेट करें", u8"Redefinir Tom da Tela"
        }},
        { "Reset All Post-FX Defaults", {
            "Reset All Post-FX Defaults", u8"إعادة ضبط كل المؤثرات للأصل", u8"Сбросить всю постобработку", u8"Alle Post-FX zurücksetzen",
            u8"Restablecer todo Post-FX", u8"सभी पोस्ट-एफएक्स रीसेट करें", u8"Redefinir Todo Pós-FX"
        }},
        { "TimeCycle Presets", {
            "TimeCycle Presets", u8"حفظ واسترجاع الإعدادات", u8"Пресеты TimeCycle", u8"TimeCycle-Presets",
            u8"Preajustes TimeCycle", u8"टाइमसाइकिल प्रीसेट", u8"Presets TimeCycle"
        }},
        { "Preset Name", {
            "Preset Name", u8"اسم الإعداد", u8"Имя пресета", u8"Preset-Name",
            u8"Nombre del preajuste", u8"प्रीसेट नाम", u8"Nome do Preset"
        }},
        { "Save Preset", {
            "Save Preset", u8"حفظ الإعداد", u8"Сохранить пресет", u8"Preset speichern",
            u8"Guardar preajuste", u8"प्रीसेट सहेजें", u8"Salvar Preset"
        }},
        { "Load Preset", {
            "Load Preset", u8"تحميل الإعداد", u8"Загрузить пресет", u8"Preset laden",
            u8"Cargar preajuste", u8"प्रीसेट लोड करें", u8"Carregar Preset"
        }},

        // Performance & Config
        { "Windows 8 / 10 / 11 Low-FPS HID Fix", {
            "Windows 8 / 10 / 11 Low-FPS HID Fix", u8"إصلاح هبوط الفريمات على ويندوز", u8"Фикс низкого FPS (Windows HID)", u8"Windows 8/10/11 Low-FPS HID-Fix",
            u8"Corrección FPS bajo (Windows HID)", u8"विंडोज़ लो-FPS HID फिक्स", u8"Correção de FPS Baixo (Windows HID)"
        }},
        { "Enable In-Process HID / DirectInput Filter", {
            "Enable In-Process HID / DirectInput Filter", u8"تفعيل فلتر HID / DirectInput التلقائي", u8"Включить фильтр HID / DirectInput", u8"HID / DirectInput-Filter aktivieren",
            u8"Activar filtro HID / DirectInput", u8"HID / DirectInput फ़िल्टर चालू करें", u8"Ativar Filtro HID / DirectInput"
        }},
        { "Also Filter HID Vendor-Defined Devices", {
            "Also Filter HID Vendor-Defined Devices", u8"فلترة أجهزة HID الإضافية كمان", u8"Фильтровать доп. HID-устройства", u8"Auch Vendor-HID-Geräte filtern",
            u8"Filtrar dispositivos HID adicionales", u8"अतिरिक्त HID डिवाइस भी फ़िल्टर करें", u8"Filtrar Dispositivos HID Extras"
        }},
        { "High-FPS Mouse Fix & Frame Pacing", {
            "High-FPS Mouse Fix & Frame Pacing", u8"إصلاح لاج الماوس على الفريمات العالية", u8"Фикс мыши при высоком FPS", u8"High-FPS Maus-Fix & Pacing",
            u8"Fix de ratón en FPS altos", u8"हाई-FPS माउस फिक्स और पेसिंग", u8"Fix de Mouse em FPS Alto"
        }},
        { "High-FPS Mouse Fix (Anti-Lag / Stutter)", {
            "High-FPS Mouse Fix (Anti-Lag / Stutter)", u8"إصلاح تأخير وتقطيع الماوس (Anti-Lag)", u8"Фикс задержки и рывков мыши", u8"Maus-Lag & Stutter Fix",
            u8"Quitar retraso y tirones de ratón", u8"माउस लैग और स्टटर फिक्स", u8"Corrigir Atraso / Engasgo do Mouse"
        }},
        { "Optional Smooth FPS Cap (0 = Off)", {
            "Optional Smooth FPS Cap (0 = Off)", u8"تثبيت فريمات ناعم اختياري (0 = مقفول)", u8"Плавный лимит FPS (0 = Выкл)", u8"Optionales FPS-Limit (0 = Aus)",
            u8"Límite FPS suave (0 = Apagado)", u8"वैकल्पिक FPS सीमा (0 = बंद)", u8"Limite de FPS Suave (0 = Deslig.)"
        }},
        { "Off", {
            "Off", u8"مقفول", u8"Выкл", u8"Aus",
            u8"No", u8"बंद", u8"Deslig."
        }},
        { "Current FPS", {
            "Current FPS", u8"الفريمات الحالية", u8"Текущий FPS", u8"Aktuelle FPS",
            u8"FPS actuales", u8"वर्तमान FPS", u8"FPS Atual"
        }},
        { "Configuration", {
            "Configuration", u8"حفظ الإعدادات", u8"Конфигурация", u8"Konfiguration",
            u8"Configuración", u8"कॉन्फ़िगरेशन", u8"Configuração"
        }},
        { "Save Settings (PrototypeModMenu.ini)", {
            "Save Settings (PrototypeModMenu.ini)", u8"حفظ الإعدادات في الملف", u8"Сохранить настройки (.ini)", u8"Einstellungen speichern (.ini)",
            u8"Guardar ajustes (.ini)", u8"सेटिंग्स सहेजें (.ini)", u8"Salvar Ajustes (.ini)"
        }},
        { "Reload Settings", {
            "Reload Settings", u8"إعادة التحميل", u8"Перезагрузить настройки", u8"Einstellungen neu laden",
            u8"Recargar ajustes", u8"सेटिंग्स फिर से लोड करें", u8"Recarregar Ajustes"
        }},
        { "Credits", {
            "Credits", u8"الحقوق", u8"Авторы", u8"Credits",
            u8"Créditos", u8"क्रेडिट्स", u8"Créditos"
        }},

        // Updates
        { "Updates & Official Links", {
            "Updates & Official Links", u8"التحديثات والروابط الرسمية", u8"Обновления и ссылки", u8"Updates & offizielle Links",
            u8"Actualizaciones y enlaces", u8"अपडेट और आधिकारिक लिंक", u8"Atualizações e Links Oficiais"
        }},
        { "Check for the latest mod updates, report issues, or grab the open-source code using the links below.", {
            "Check for the latest mod updates, report issues, or grab the open-source code using the links below.",
            u8"تابع أحدث تحديثات المود، أو بلغ عن مشكلة، أو شوف الكود مفتوح المصدر من الروابط دي.",
            u8"Проверяйте обновления мода, сообщайте об ошибках или откройте исходный код по ссылкам ниже.",
            u8"Prüfe auf Mod-Updates, melde Fehler oder lade den Open-Source-Code über die Links unten.",
            u8"Busca actualizaciones, reporta errores o descarga el código abierto en los enlaces de abajo.",
            u8"नवीनतम मॉड अपडेट देखें, समस्या बताएं, या नीचे दिए गए लिंक से ओपन-सोर्स कोड प्राप्त करें।",
            u8"Confira atualizações, relate problemas ou acesse o código-fonte pelos links abaixo."
        }},
        { "Nexus Mods Profile (Mods Page)", {
            "Nexus Mods Profile (Mods Page)", u8"صفحتي على Nexus Mods", u8"Профиль Nexus Mods", u8"Nexus Mods Profil",
            u8"Perfil de Nexus Mods", u8"Nexus Mods प्रोफ़ाइल", u8"Perfil Nexus Mods"
        }},
        { "My Links (bio.site/Sensin.mod)", {
            "My Links (bio.site/Sensin.mod)", u8"كل روابطي (bio.site/Sensin.mod)", u8"Мои ссылки (bio.site/Sensin.mod)", u8"Meine Links (bio.site/Sensin.mod)",
            u8"Mis enlaces (bio.site/Sensin.mod)", u8"मेरे लिंक (bio.site/Sensin.mod)", u8"Meus Links (bio.site/Sensin.mod)"
        }},
        { "GitHub Repository (Open Source)", {
            "GitHub Repository (Open Source)", u8"مستودع GitHub (مفتوح المصدر)", u8"Репозиторий GitHub", u8"GitHub-Repository (Open Source)",
            u8"Repositorio GitHub (Código abierto)", u8"GitHub रिपॉजिटरी (ओपन सोर्स)", u8"Repositório GitHub (Código Aberto)"
        }},

        // Trainer Navigation Hints
        { "Back", {
            "Back", u8"رجوع", u8"Назад", u8"Zurück",
            u8"Volver", u8"वापस", u8"Voltar"
        }},
        { "ON", {
            "ON", u8"شغال", u8"ВКЛ", u8"AN",
            u8"SÍ", u8"चालू", u8"LIG"
        }},
        { "OFF", {
            "OFF", u8"مقفول", u8"ВЫКЛ", u8"AUS",
            u8"NO", u8"बंद", u8"DES"
        }},
        { "Arrows/Num: Nav  |  Enter: Select  |  Back/RMB: Return", {
            "Arrows/Num: Nav  |  Enter: Select  |  Back/RMB: Return",
            u8"الأسهم: تنقل | Enter: اختيار | Backspace/كليك يمين: رجوع",
            u8"Стрелки: Навиг. | Enter: Выбор | Back/ПКМ: Назад",
            u8"Pfeile: Nav | Enter: Wählen | Back/RMB: Zurück",
            u8"Flechas: Nav | Enter: Elegir | Back/RMB: Volver",
            u8"तीर: नेविगेट | Enter: चुनें | Back/RMB: वापस",
            u8"Setas: Nav | Enter: Selec. | Back/RMB: Voltar"
        }},
    };
    return kTable;
}

inline const char* T(const char* en) {
    int lang = ModRuntime::g_config.language;
    if (lang <= 0 || lang >= LANG_COUNT) return en;

    const auto& table = GetTable();
    auto it = table.find(en);
    const char* raw = (it != table.end()) ? it->second[lang] : en;

    if (lang == LANG_AR) {
        static thread_local std::string arSlots[128];
        static thread_local int arIdx = 0;
        int idx = arIdx;
        arIdx = (arIdx + 1) & 127;
        arSlots[idx] = ArabicUI::ShapeAndReorderArabic(raw);
        return arSlots[idx].c_str();
    }
    if (lang == LANG_HI) {
        static thread_local std::string hiSlots[128];
        static thread_local int hiIdx = 0;
        int idx = hiIdx;
        hiIdx = (hiIdx + 1) & 127;
        hiSlots[idx] = ReorderDevanagariShortI(raw);
        return hiSlots[idx].c_str();
    }
    return raw;
}

inline const char* GetLanguageNativeName(int lang) {
    switch (lang) {
    case LANG_EN: return "English";
    case LANG_AR: return T("Arabic (Egypt)");
    case LANG_RU: return u8"Русский";
    case LANG_DE: return u8"Deutsch";
    case LANG_ES: return u8"Español";
    case LANG_HI: return T("Hindi (India)");
    case LANG_PT: return u8"Português";
    default:      return "English";
    }
}

} // namespace Loc
