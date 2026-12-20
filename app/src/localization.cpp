#include "localization.hpp"

#include <algorithm>
#include <unordered_map>

namespace opennow
{
namespace
{

using Dictionary = std::unordered_map<std::string, std::string>;

std::string g_language = "en";

const Dictionary& DictionaryFor(const std::string& code)
{
    static const Dictionary empty;
    static const std::unordered_map<std::string, Dictionary> dictionaries = {
        {"ru", {
            {"Selected server", "Выбранный сервер"}, {"Next value", "Следующее значение"},
            {"Enable diagnostic logging for troubleshooting. Applies after saving.", "Включите диагностические журналы для поиска проблем. Применяется после сохранения."},
            {"Store", "Магазин"}, {"Library", "Библиотека"}, {"Settings", "Настройки"},
            {"My Library", "Моя библиотека"}, {"Search", "Поиск"}, {"Close", "Закрыть"},
            {"Cancel", "Отмена"}, {"Account", "Аккаунт"}, {"Stream", "Поток"},
            {"Game", "Игра"}, {"Controls", "Управление"}, {"Audio", "Аудио"},
            {"Storage", "Хранилище"}, {"Interface", "Интерфейс"},
            {"Language", "Язык интерфейса"}, {"Choose the launcher language.", "Выберите язык интерфейса приложения."},
            {"CATEGORIES", "КАТЕГОРИИ"}, {"All changes saved", "Все изменения сохранены"},
            {"Unsaved changes  |  X Save", "Есть изменения  |  X Сохранить"},
            {"Settings are already up to date", "Настройки уже актуальны"},
            {"Settings saved; changes apply to the next stream", "Настройки сохранены; параметры потока применятся к следующему сеансу"},
            {"Unsaved changes reverted", "Несохраненные изменения отменены"},
            {"Quality profile", "Профиль качества"}, {"Preset", "Профиль"},
            {"Resolution", "Разрешение"}, {"Frame rate", "Частота кадров"},
            {"Maximum bitrate", "Максимальный битрейт"}, {"Motion clarity", "Четкость в движении"},
            {"Video backend", "Видеодекодер"}, {"Decoder & delivery", "Декодирование и доставка"},
            {"Recovery", "Восстановление"}, {"Diagnostics", "Диагностика"},
            {"Debug diagnostics", "Отладочная диагностика"}, {"Enabled", "Включено"},
            {"Disabled", "Выключено"}, {"Muted", "Без звука"},
            {"Stream audio", "Звук трансляции"}, {"Audio output", "Вывод звука"},
            {"Volume boost", "Усиление громкости"}, {"Playback buffer", "Буфер воспроизведения"},
            {"Output format", "Формат вывода"}, {"Game preferences", "Настройки игры"},
            {"Game language", "Язык игры"}, {"Save in-game graphics settings", "Сохранять настройки графики игры"},
            {"Controller layout", "Раскладка контроллера"}, {"Face buttons", "Кнопки ABXY"},
            {"Connected account", "Подключенный аккаунт"}, {"Status", "Статус"},
            {"Not connected", "Не подключен"}, {"User", "Пользователь"},
            {"Membership", "Подписка"}, {"Provider", "Провайдер"},
            {"Authentication", "Авторизация"}, {"Quick sign-in", "Быстрый вход"},
            {"Saved accounts", "Сохраненные аккаунты"}, {"Session", "Сессия"},
            {"Session details", "Данные сессии"}, {"Refresh authorization", "Обновить авторизацию"},
            {"Choose saved account", "Выбрать сохраненный аккаунт"}, {"Forget saved passwords", "Забыть сохраненные пароли"},
            {"Account removal", "Удаление аккаунта"}, {"Remove active account", "Удалить активный аккаунт"},
            {"Remove every account", "Удалить все аккаунты"}, {"View", "Открыть"},
            {"Refresh", "Обновить"}, {"Choose", "Выбрать"}, {"Forget", "Забыть"},
            {"Remove", "Удалить"}, {"Remove all", "Удалить все"}, {"Restore", "Восстановить"},
            {"Cover cache", "Кэш обложек"}, {"Cover files", "Файлы обложек"},
            {"Disk usage", "Использование диска"}, {"Public catalog", "Публичный каталог"},
            {"Owned library", "Моя библиотека"}, {"Loaded", "Загружено"}, {"Not loaded", "Не загружено"},
            {"Inspect shared cache", "Проверить общий кэш"}, {"Clear cover artwork", "Очистить обложки"},
            {"Inspect", "Проверить"}, {"Clear", "Очистить"}, {"System", "Система"},
            {"Open diagnostics", "Открыть диагностику"}, {"Open", "Открыть"},
            {"Sign in to GeForce NOW", "Войти в GeForce NOW"}, {"Refresh library", "Обновить библиотеку"},
            {"Sign out", "Выйти"}, {"Add another account", "Добавить аккаунт"},
            {"Reconnect this account", "Переподключить аккаунт"}, {"No account", "Нет аккаунта"},
            {"Play on GeForce NOW", "Играть в GeForce NOW"}, {"Play from Store", "Играть из магазина"},
            {"In your library", "В вашей библиотеке"}, {"Supported in GeForce NOW", "Поддерживается в GeForce NOW"},
            {"Choose game store", "Выберите магазин игры"}, {"Not Logged In", "Вход не выполнен"},
            {"Launch Error", "Ошибка запуска"}, {"NOW LOADING", "ЗАПУСК"},
            {"Checking your NVIDIA account", "Проверка аккаунта NVIDIA"},
            {"Requesting a cloud rig", "Запрос облачного компьютера"},
            {"Waiting in queue...", "Ожидание в очереди..."}, {"Preparing your cloud rig", "Подготовка облачного компьютера"},
            {"Waiting for an available cloud rig", "Ожидание свободного облачного компьютера"},
            {"Session could not start", "Не удалось запустить сессию"}, {"Cancel session", "Отменить сессию"},
            {"Choose how to sign in", "Выберите способ входа"}, {"Welcome back", "С возвращением"},
            {"Connect your account", "Подключите аккаунт"}, {"NVIDIA account", "Аккаунт NVIDIA"},
            {"No saved account yet", "Сохраненного аккаунта пока нет"}, {"QUICK SIGN-IN READY", "БЫСТРЫЙ ВХОД ГОТОВ"},
            {"NEW ACCOUNT", "НОВЫЙ АККАУНТ"}, {"Use another NVIDIA account", "Использовать другой аккаунт NVIDIA"},
            {"Enter email and password", "Ввести почту и пароль"}, {"Phone / PC fallback for CAPTCHA or passkey", "Вход через телефон / ПК для CAPTCHA или ключа доступа"},
            {"SIGN-IN PREFERENCES", "НАСТРОЙКИ ВХОДА"}, {"Remember sign-in: ON", "Запоминать вход: ВКЛ"},
            {"Cancel active sign-in", "Отменить текущий вход"}, {"Approve the NVIDIA sign-in by email", "Подтвердите вход NVIDIA по электронной почте"},
            {"Cancel sign-in", "Отменить вход"}, {"Signing in directly with NVIDIA...", "Вход напрямую через NVIDIA..."},
            {"Sign-in cancelled", "Вход отменен"}, {"Waiting for NVIDIA verification", "Ожидание подтверждения NVIDIA"},
            {"Login failed", "Ошибка входа"}, {"Checking saved sign-in", "Проверка сохраненного входа"},
            {"SAVED NVIDIA ACCOUNT", "СОХРАНЕННЫЙ АККАУНТ NVIDIA"},
            {"All", "Все"}, {"Favorites", "Избранное"}, {"Favorite", "Избранное"},
            {"New collection", "Новая коллекция"}, {"New collection...", "Новая коллекция..."},
            {"Next view", "Следующий вид"}, {"Options", "Параметры"}, {"Page", "Страница"},
            {"Library options", "Параметры библиотеки"}, {"Add to favorites", "Добавить в избранное"},
            {"Remove from favorites", "Убрать из избранного"}, {"Collections", "Коллекции"},
            {"Collections...", "Коллекции..."}, {"Remove from {0}", "Убрать из «{0}»"},
            {"Rename {0}...", "Переименовать «{0}»..."}, {"Delete {0}", "Удалить «{0}»"},
            {"Delete", "Удалить"}, {"Done", "Готово"},
            {"Enter a collection name", "Введите название коллекции"},
            {"Rename collection", "Переименовать коллекцию"},
            {"Delete the collection \"{0}\"? Its games stay in your library.", "Удалить коллекцию «{0}»? Ее игры останутся в библиотеке."},
            {"Added to favorites", "Добавлено в избранное"},
            {"Removed from favorites", "Убрано из избранного"}, {"Removed from {0}", "Убрано из «{0}»"},
            {"Collection created", "Коллекция создана"}, {"Collection renamed", "Коллекция переименована"},
            {"Collection deleted", "Коллекция удалена"},
            {"Enter a name with 1 to 24 characters.", "Введите название от 1 до 24 символов."},
            {"A collection with this name already exists.", "Коллекция с таким названием уже существует."},
            {"You can create at most 32 collections.", "Можно создать не более 32 коллекций."},
            {"Favorites and collections could not be saved. Check the SD card.", "Не удалось сохранить избранное и коллекции. Проверьте SD-карту."},
            {"The library view could not be saved. Check the SD card.", "Не удалось сохранить вид библиотеки. Проверьте SD-карту."},
            {"No favorites yet. Press R3 on a game to add it.", "В избранном пока ничего нет. Нажмите R3 на игре, чтобы добавить ее."},
            {"This collection is empty. Press L3 on a game in another view and choose Collections.", "Эта коллекция пуста. Нажмите L3 на игре в другом виде и выберите «Коллекции»."},
            {"No game in this view matches the store filter.", "В этом виде нет игр для выбранного магазина."},
            {"On", "Вкл."}, {"Off", "Выкл."}, {"None", "Нет"}
        }},
        {"uk", {
            {"Selected server", "Вибраний сервер"}, {"Next value", "Наступне значення"},
            {"Enable diagnostic logging for troubleshooting. Applies after saving.", "Увімкніть діагностичні журнали для пошуку проблем. Застосовується після збереження."},
            {"Store", "Магазин"}, {"Library", "Бібліотека"}, {"Settings", "Налаштування"},
            {"My Library", "Моя бібліотека"}, {"Search", "Пошук"}, {"Close", "Закрити"},
            {"Cancel", "Скасувати"}, {"Account", "Обліковий запис"}, {"Stream", "Трансляція"},
            {"Game", "Гра"}, {"Controls", "Керування"}, {"Audio", "Аудіо"},
            {"Storage", "Сховище"}, {"Interface", "Інтерфейс"}, {"Language", "Мова інтерфейсу"},
            {"Choose the launcher language.", "Виберіть мову інтерфейсу застосунку."},
            {"CATEGORIES", "КАТЕГОРІЇ"}, {"All changes saved", "Усі зміни збережено"},
            {"Unsaved changes  |  X Save", "Є зміни  |  X Зберегти"},
            {"Quality profile", "Профіль якості"}, {"Preset", "Профіль"}, {"Resolution", "Роздільна здатність"},
            {"Frame rate", "Частота кадрів"}, {"Maximum bitrate", "Максимальний бітрейт"},
            {"Diagnostics", "Діагностика"}, {"Enabled", "Увімкнено"}, {"Disabled", "Вимкнено"},
            {"Stream audio", "Звук трансляції"}, {"Volume boost", "Підсилення гучності"},
            {"Game preferences", "Налаштування гри"}, {"Game language", "Мова гри"},
            {"Controller layout", "Розкладка контролера"}, {"Face buttons", "Кнопки ABXY"},
            {"Connected account", "Підключений обліковий запис"}, {"Status", "Стан"},
            {"Not connected", "Не підключено"}, {"User", "Користувач"}, {"Membership", "Підписка"},
            {"Authentication", "Авторизація"}, {"Quick sign-in", "Швидкий вхід"},
            {"Saved accounts", "Збережені облікові записи"}, {"Session", "Сеанс"},
            {"Refresh", "Оновити"}, {"Choose", "Вибрати"}, {"Remove", "Видалити"},
            {"Cover cache", "Кеш обкладинок"}, {"System", "Система"},
            {"Sign in to GeForce NOW", "Увійти в GeForce NOW"}, {"Refresh library", "Оновити бібліотеку"},
            {"Sign out", "Вийти"}, {"Play on GeForce NOW", "Грати в GeForce NOW"},
            {"In your library", "У вашій бібліотеці"}, {"NOW LOADING", "ЗАПУСК"},
            {"Checking your NVIDIA account", "Перевірка облікового запису NVIDIA"},
            {"Waiting in queue...", "Очікування в черзі..."}, {"Preparing your cloud rig", "Підготовка хмарного комп'ютера"},
            {"Cancel session", "Скасувати сеанс"}, {"Choose how to sign in", "Виберіть спосіб входу"},
            {"Welcome back", "З поверненням"}, {"Use another NVIDIA account", "Інший обліковий запис NVIDIA"},
            {"Enter email and password", "Ввести пошту та пароль"}, {"Login failed", "Помилка входу"},
            {"All", "Усі"}, {"Favorites", "Обране"}, {"Favorite", "Обране"},
            {"New collection", "Нова колекція"}, {"New collection...", "Нова колекція..."},
            {"Next view", "Наступний вигляд"}, {"Options", "Параметри"}, {"Page", "Сторінка"},
            {"Library options", "Параметри бібліотеки"}, {"Add to favorites", "Додати до обраного"},
            {"Remove from favorites", "Прибрати з обраного"}, {"Collections", "Колекції"},
            {"Collections...", "Колекції..."}, {"Remove from {0}", "Прибрати з «{0}»"},
            {"Rename {0}...", "Перейменувати «{0}»..."}, {"Delete {0}", "Видалити «{0}»"},
            {"Delete", "Видалити"}, {"Done", "Готово"},
            {"Enter a collection name", "Введіть назву колекції"},
            {"Rename collection", "Перейменувати колекцію"},
            {"Delete the collection \"{0}\"? Its games stay in your library.", "Видалити колекцію «{0}»? Її ігри залишаться в бібліотеці."},
            {"Added to favorites", "Додано до обраного"}, {"Removed from favorites", "Прибрано з обраного"},
            {"Removed from {0}", "Прибрано з «{0}»"}, {"Collection created", "Колекцію створено"},
            {"Collection renamed", "Колекцію перейменовано"}, {"Collection deleted", "Колекцію видалено"},
            {"Enter a name with 1 to 24 characters.", "Введіть назву від 1 до 24 символів."},
            {"A collection with this name already exists.", "Колекція з такою назвою вже існує."},
            {"You can create at most 32 collections.", "Можна створити не більше 32 колекцій."},
            {"Favorites and collections could not be saved. Check the SD card.", "Не вдалося зберегти обране й колекції. Перевірте SD-картку."},
            {"The library view could not be saved. Check the SD card.", "Не вдалося зберегти вигляд бібліотеки. Перевірте SD-картку."},
            {"No favorites yet. Press R3 on a game to add it.", "В обраному ще нічого немає. Натисніть R3 на грі, щоб додати її."},
            {"This collection is empty. Press L3 on a game in another view and choose Collections.", "Ця колекція порожня. Натисніть L3 на грі в іншому вигляді та виберіть «Колекції»."},
            {"No game in this view matches the store filter.", "У цьому вигляді немає ігор для вибраного магазину."},
            {"On", "Увімк."}, {"Off", "Вимк."}, {"None", "Немає"}
        }},
        {"es", {
            {"Selected server", "Servidor seleccionado"}, {"Next value", "Siguiente valor"},
            {"Enable diagnostic logging for troubleshooting. Applies after saving.", "Activa el registro de diagnóstico para resolver problemas. Se aplica al guardar."},
            {"Store", "Tienda"}, {"Library", "Biblioteca"}, {"Settings", "Ajustes"}, {"My Library", "Mi biblioteca"},
            {"Search", "Buscar"}, {"Close", "Cerrar"}, {"Cancel", "Cancelar"}, {"Account", "Cuenta"},
            {"Stream", "Transmisión"}, {"Game", "Juego"}, {"Controls", "Controles"}, {"Audio", "Audio"},
            {"Storage", "Almacenamiento"}, {"Interface", "Interfaz"}, {"Language", "Idioma de la interfaz"},
            {"Choose the launcher language.", "Elige el idioma de la aplicación."}, {"CATEGORIES", "CATEGORÍAS"},
            {"All changes saved", "Todos los cambios guardados"}, {"Unsaved changes  |  X Save", "Cambios sin guardar  |  X Guardar"},
            {"Quality profile", "Perfil de calidad"}, {"Preset", "Preajuste"}, {"Resolution", "Resolución"},
            {"Frame rate", "Frecuencia de imagen"}, {"Maximum bitrate", "Bitrate máximo"},
            {"Diagnostics", "Diagnóstico"}, {"Enabled", "Activado"}, {"Disabled", "Desactivado"},
            {"Stream audio", "Audio de transmisión"}, {"Volume boost", "Amplificación de volumen"},
            {"Game preferences", "Preferencias del juego"}, {"Game language", "Idioma del juego"},
            {"Controller layout", "Distribución del mando"}, {"Face buttons", "Botones ABXY"},
            {"Connected account", "Cuenta conectada"}, {"Status", "Estado"}, {"Not connected", "Sin conexión"},
            {"Quick sign-in", "Inicio rápido"}, {"Saved accounts", "Cuentas guardadas"},
            {"Refresh", "Actualizar"}, {"Choose", "Elegir"}, {"Remove", "Eliminar"},
            {"Sign in to GeForce NOW", "Iniciar sesión en GeForce NOW"}, {"Refresh library", "Actualizar biblioteca"},
            {"Sign out", "Cerrar sesión"}, {"Play on GeForce NOW", "Jugar en GeForce NOW"},
            {"In your library", "En tu biblioteca"}, {"NOW LOADING", "CARGANDO"},
            {"Checking your NVIDIA account", "Comprobando tu cuenta NVIDIA"}, {"Waiting in queue...", "Esperando en la cola..."},
            {"Preparing your cloud rig", "Preparando tu equipo en la nube"}, {"Cancel session", "Cancelar sesión"},
            {"Choose how to sign in", "Elige cómo iniciar sesión"}, {"Welcome back", "Bienvenido de nuevo"},
            {"Enter email and password", "Introducir correo y contraseña"}, {"Login failed", "Error de inicio de sesión"},
            {"All", "Todos"}, {"Favorites", "Favoritos"}, {"Favorite", "Favorito"},
            {"New collection", "Nueva colección"}, {"New collection...", "Nueva colección..."},
            {"Next view", "Vista siguiente"}, {"Options", "Opciones"}, {"Page", "Página"},
            {"Library options", "Opciones de la biblioteca"}, {"Add to favorites", "Añadir a favoritos"},
            {"Remove from favorites", "Quitar de favoritos"}, {"Collections", "Colecciones"},
            {"Collections...", "Colecciones..."}, {"Remove from {0}", "Quitar de {0}"},
            {"Rename {0}...", "Cambiar el nombre de {0}..."}, {"Delete {0}", "Eliminar {0}"},
            {"Delete", "Eliminar"}, {"Done", "Listo"},
            {"Enter a collection name", "Escribe el nombre de la colección"},
            {"Rename collection", "Cambiar el nombre de la colección"},
            {"Delete the collection \"{0}\"? Its games stay in your library.", "¿Eliminar la colección «{0}»? Sus juegos permanecen en tu biblioteca."},
            {"Added to favorites", "Añadido a favoritos"},
            {"Removed from favorites", "Quitado de favoritos"}, {"Removed from {0}", "Quitado de {0}"},
            {"Collection created", "Colección creada"},
            {"Collection renamed", "Nombre de la colección cambiado"},
            {"Collection deleted", "Colección eliminada"},
            {"Enter a name with 1 to 24 characters.", "Escribe un nombre de 1 a 24 caracteres."},
            {"A collection with this name already exists.", "Ya existe una colección con este nombre."},
            {"You can create at most 32 collections.", "Puedes crear 32 colecciones como máximo."},
            {"Favorites and collections could not be saved. Check the SD card.", "No se pudieron guardar los favoritos y las colecciones. Comprueba la tarjeta SD."},
            {"The library view could not be saved. Check the SD card.", "No se pudo guardar la vista de la biblioteca. Comprueba la tarjeta SD."},
            {"No favorites yet. Press R3 on a game to add it.", "Aún no hay favoritos. Pulsa R3 en un juego para añadirlo."},
            {"This collection is empty. Press L3 on a game in another view and choose Collections.", "Esta colección está vacía. Pulsa L3 en un juego de otra vista y elige Colecciones."},
            {"No game in this view matches the store filter.", "Ningún juego de esta vista coincide con el filtro de tienda."},
            {"On", "Sí"}, {"Off", "No"}, {"None", "Ninguno"}
        }},
        {"it", {
            {"Selected server", "Server selezionato"}, {"Next value", "Valore successivo"},
            {"Enable diagnostic logging for troubleshooting. Applies after saving.", "Attiva i log diagnostici per risolvere i problemi. Si applica dopo il salvataggio."},
            {"Store", "Negozio"}, {"Library", "Libreria"}, {"Settings", "Impostazioni"}, {"My Library", "La mia libreria"},
            {"Search", "Cerca"}, {"Close", "Chiudi"}, {"Cancel", "Annulla"}, {"Account", "Account"},
            {"Stream", "Streaming"}, {"Game", "Gioco"}, {"Controls", "Comandi"}, {"Audio", "Audio"},
            {"Storage", "Archiviazione"}, {"Interface", "Interfaccia"}, {"Language", "Lingua dell'interfaccia"},
            {"Choose the launcher language.", "Scegli la lingua dell'applicazione."}, {"CATEGORIES", "CATEGORIE"},
            {"All changes saved", "Tutte le modifiche sono salvate"}, {"Unsaved changes  |  X Save", "Modifiche non salvate  |  X Salva"},
            {"Quality profile", "Profilo qualità"}, {"Preset", "Profilo"}, {"Resolution", "Risoluzione"},
            {"Frame rate", "Frequenza fotogrammi"}, {"Maximum bitrate", "Bitrate massimo"},
            {"Diagnostics", "Diagnostica"}, {"Enabled", "Attivo"}, {"Disabled", "Disattivato"},
            {"Game language", "Lingua del gioco"}, {"Controller layout", "Layout controller"},
            {"Connected account", "Account collegato"}, {"Quick sign-in", "Accesso rapido"},
            {"Refresh", "Aggiorna"}, {"Choose", "Scegli"}, {"Remove", "Rimuovi"},
            {"Sign in to GeForce NOW", "Accedi a GeForce NOW"}, {"Refresh library", "Aggiorna libreria"},
            {"Sign out", "Esci"}, {"Play on GeForce NOW", "Gioca su GeForce NOW"}, {"In your library", "Nella tua libreria"},
            {"NOW LOADING", "CARICAMENTO"}, {"Checking your NVIDIA account", "Verifica dell'account NVIDIA"},
            {"Waiting in queue...", "In attesa in coda..."}, {"Preparing your cloud rig", "Preparazione del PC cloud"},
            {"Cancel session", "Annulla sessione"}, {"Choose how to sign in", "Scegli come accedere"},
            {"Welcome back", "Bentornato"}, {"Login failed", "Accesso non riuscito"},
            {"All", "Tutti"}, {"Favorites", "Preferiti"}, {"Favorite", "Preferito"},
            {"New collection", "Nuova raccolta"}, {"New collection...", "Nuova raccolta..."},
            {"Next view", "Vista successiva"}, {"Options", "Opzioni"}, {"Page", "Pagina"},
            {"Library options", "Opzioni della libreria"}, {"Add to favorites", "Aggiungi ai preferiti"},
            {"Remove from favorites", "Rimuovi dai preferiti"}, {"Collections", "Raccolte"},
            {"Collections...", "Raccolte..."}, {"Remove from {0}", "Rimuovi da {0}"},
            {"Rename {0}...", "Rinomina {0}..."}, {"Delete {0}", "Elimina {0}"}, {"Delete", "Elimina"},
            {"Done", "Fatto"}, {"Enter a collection name", "Inserisci il nome della raccolta"},
            {"Rename collection", "Rinomina raccolta"},
            {"Delete the collection \"{0}\"? Its games stay in your library.", "Eliminare la raccolta \"{0}\"? I suoi giochi restano nella libreria."},
            {"Added to favorites", "Aggiunto ai preferiti"},
            {"Removed from favorites", "Rimosso dai preferiti"}, {"Removed from {0}", "Rimosso da {0}"},
            {"Collection created", "Raccolta creata"}, {"Collection renamed", "Raccolta rinominata"},
            {"Collection deleted", "Raccolta eliminata"},
            {"Enter a name with 1 to 24 characters.", "Inserisci un nome da 1 a 24 caratteri."},
            {"A collection with this name already exists.", "Esiste già una raccolta con questo nome."},
            {"You can create at most 32 collections.", "Puoi creare al massimo 32 raccolte."},
            {"Favorites and collections could not be saved. Check the SD card.", "Impossibile salvare i preferiti e le raccolte. Controlla la scheda SD."},
            {"The library view could not be saved. Check the SD card.", "Impossibile salvare la vista della libreria. Controlla la scheda SD."},
            {"No favorites yet. Press R3 on a game to add it.", "Ancora nessun preferito. Premi R3 su un gioco per aggiungerlo."},
            {"This collection is empty. Press L3 on a game in another view and choose Collections.", "Questa raccolta è vuota. Premi L3 su un gioco in un'altra vista e scegli Raccolte."},
            {"No game in this view matches the store filter.", "Nessun gioco in questa vista corrisponde al filtro del negozio."},
            {"On", "Sì"}, {"Off", "No"}, {"None", "Nessuno"}
        }},
        {"fr", {
            {"Selected server", "Serveur sélectionné"}, {"Next value", "Valeur suivante"},
            {"Enable diagnostic logging for troubleshooting. Applies after saving.", "Activez les journaux de diagnostic pour résoudre les problèmes. Le changement s’applique après l’enregistrement."},
            {"Store", "Boutique"}, {"Library", "Bibliothèque"}, {"Settings", "Paramètres"}, {"My Library", "Ma bibliothèque"},
            {"Search", "Rechercher"}, {"Close", "Fermer"}, {"Cancel", "Annuler"}, {"Account", "Compte"},
            {"Stream", "Streaming"}, {"Game", "Jeu"}, {"Controls", "Commandes"}, {"Audio", "Audio"},
            {"Storage", "Stockage"}, {"Interface", "Interface"}, {"Language", "Langue de l'interface"},
            {"Choose the launcher language.", "Choisissez la langue de l'application."}, {"CATEGORIES", "CATÉGORIES"},
            {"All changes saved", "Toutes les modifications sont enregistrées"}, {"Unsaved changes  |  X Save", "Modifications non enregistrées  |  X Enregistrer"},
            {"Quality profile", "Profil de qualité"}, {"Preset", "Préréglage"}, {"Resolution", "Résolution"},
            {"Frame rate", "Fréquence d'images"}, {"Maximum bitrate", "Débit maximal"},
            {"Diagnostics", "Diagnostic"}, {"Enabled", "Activé"}, {"Disabled", "Désactivé"},
            {"Stream audio", "Audio du streaming"}, {"Game language", "Langue du jeu"},
            {"Controller layout", "Disposition de la manette"}, {"Connected account", "Compte connecté"},
            {"Quick sign-in", "Connexion rapide"}, {"Refresh", "Actualiser"}, {"Choose", "Choisir"}, {"Remove", "Supprimer"},
            {"Sign in to GeForce NOW", "Se connecter à GeForce NOW"}, {"Refresh library", "Actualiser la bibliothèque"},
            {"Sign out", "Se déconnecter"}, {"Play on GeForce NOW", "Jouer sur GeForce NOW"}, {"In your library", "Dans votre bibliothèque"},
            {"NOW LOADING", "CHARGEMENT"}, {"Checking your NVIDIA account", "Vérification de votre compte NVIDIA"},
            {"Waiting in queue...", "En attente dans la file..."}, {"Preparing your cloud rig", "Préparation de votre machine cloud"},
            {"Cancel session", "Annuler la session"}, {"Choose how to sign in", "Choisissez comment vous connecter"},
            {"Welcome back", "Bon retour"}, {"Login failed", "Échec de la connexion"},
            {"All", "Tous"}, {"Favorites", "Favoris"}, {"Favorite", "Favori"},
            {"New collection", "Nouvelle collection"}, {"New collection...", "Nouvelle collection..."},
            {"Next view", "Vue suivante"}, {"Options", "Options"}, {"Page", "Page"},
            {"Library options", "Options de la bibliothèque"}, {"Add to favorites", "Ajouter aux favoris"},
            {"Remove from favorites", "Retirer des favoris"}, {"Collections", "Collections"},
            {"Collections...", "Collections..."}, {"Remove from {0}", "Retirer de {0}"},
            {"Rename {0}...", "Renommer {0}..."}, {"Delete {0}", "Supprimer {0}"}, {"Delete", "Supprimer"},
            {"Done", "Terminé"}, {"Enter a collection name", "Saisissez le nom de la collection"},
            {"Rename collection", "Renommer la collection"},
            {"Delete the collection \"{0}\"? Its games stay in your library.", "Supprimer la collection « {0} » ? Ses jeux restent dans votre bibliothèque."},
            {"Added to favorites", "Ajouté aux favoris"}, {"Removed from favorites", "Retiré des favoris"},
            {"Removed from {0}", "Retiré de {0}"}, {"Collection created", "Collection créée"},
            {"Collection renamed", "Collection renommée"}, {"Collection deleted", "Collection supprimée"},
            {"Enter a name with 1 to 24 characters.", "Saisissez un nom de 1 à 24 caractères."},
            {"A collection with this name already exists.", "Une collection porte déjà ce nom."},
            {"You can create at most 32 collections.", "Vous pouvez créer 32 collections au maximum."},
            {"Favorites and collections could not be saved. Check the SD card.", "Impossible d'enregistrer les favoris et les collections. Vérifiez la carte SD."},
            {"The library view could not be saved. Check the SD card.", "Impossible d'enregistrer la vue de la bibliothèque. Vérifiez la carte SD."},
            {"No favorites yet. Press R3 on a game to add it.", "Aucun favori pour le moment. Appuyez sur R3 sur un jeu pour l'ajouter."},
            {"This collection is empty. Press L3 on a game in another view and choose Collections.", "Cette collection est vide. Appuyez sur L3 sur un jeu dans une autre vue et choisissez Collections."},
            {"No game in this view matches the store filter.", "Aucun jeu de cette vue ne correspond au filtre de boutique."},
            {"On", "Oui"}, {"Off", "Non"}, {"None", "Aucun"}
        }},
        {"pl", {
            {"Selected server", "Wybrany serwer"}, {"Next value", "Następna wartość"},
            {"Enable diagnostic logging for troubleshooting. Applies after saving.", "Włącz dzienniki diagnostyczne, aby rozwiązywać problemy. Zmiana działa po zapisaniu."},
            {"Store", "Sklep"}, {"Library", "Biblioteka"}, {"Settings", "Ustawienia"}, {"My Library", "Moja biblioteka"},
            {"Search", "Szukaj"}, {"Close", "Zamknij"}, {"Cancel", "Anuluj"}, {"Account", "Konto"},
            {"Stream", "Strumień"}, {"Game", "Gra"}, {"Controls", "Sterowanie"}, {"Audio", "Dźwięk"},
            {"Storage", "Pamięć"}, {"Interface", "Interfejs"}, {"Language", "Język interfejsu"},
            {"Choose the launcher language.", "Wybierz język aplikacji."}, {"CATEGORIES", "KATEGORIE"},
            {"All changes saved", "Wszystkie zmiany zapisano"}, {"Unsaved changes  |  X Save", "Niezapisane zmiany  |  X Zapisz"},
            {"Quality profile", "Profil jakości"}, {"Preset", "Profil"}, {"Resolution", "Rozdzielczość"},
            {"Frame rate", "Liczba klatek"}, {"Maximum bitrate", "Maksymalny bitrate"},
            {"Diagnostics", "Diagnostyka"}, {"Enabled", "Włączone"}, {"Disabled", "Wyłączone"},
            {"Game language", "Język gry"}, {"Controller layout", "Układ kontrolera"},
            {"Connected account", "Połączone konto"}, {"Quick sign-in", "Szybkie logowanie"},
            {"Refresh", "Odśwież"}, {"Choose", "Wybierz"}, {"Remove", "Usuń"},
            {"Sign in to GeForce NOW", "Zaloguj do GeForce NOW"}, {"Refresh library", "Odśwież bibliotekę"},
            {"Sign out", "Wyloguj"}, {"Play on GeForce NOW", "Graj w GeForce NOW"}, {"In your library", "W twojej bibliotece"},
            {"NOW LOADING", "URUCHAMIANIE"}, {"Checking your NVIDIA account", "Sprawdzanie konta NVIDIA"},
            {"Waiting in queue...", "Oczekiwanie w kolejce..."}, {"Preparing your cloud rig", "Przygotowywanie komputera w chmurze"},
            {"Cancel session", "Anuluj sesję"}, {"Choose how to sign in", "Wybierz sposób logowania"},
            {"Welcome back", "Witaj ponownie"}, {"Login failed", "Logowanie nie powiodło się"},
            {"All", "Wszystkie"}, {"Favorites", "Ulubione"}, {"Favorite", "Ulubiona"},
            {"New collection", "Nowa kolekcja"}, {"New collection...", "Nowa kolekcja..."},
            {"Next view", "Następny widok"}, {"Options", "Opcje"}, {"Page", "Strona"},
            {"Library options", "Opcje biblioteki"}, {"Add to favorites", "Dodaj do ulubionych"},
            {"Remove from favorites", "Usuń z ulubionych"}, {"Collections", "Kolekcje"},
            {"Collections...", "Kolekcje..."}, {"Remove from {0}", "Usuń z „{0}”"},
            {"Rename {0}...", "Zmień nazwę „{0}”..."}, {"Delete {0}", "Usuń „{0}”"}, {"Delete", "Usuń"},
            {"Done", "Gotowe"}, {"Enter a collection name", "Wpisz nazwę kolekcji"},
            {"Rename collection", "Zmień nazwę kolekcji"},
            {"Delete the collection \"{0}\"? Its games stay in your library.", "Usunąć kolekcję „{0}”? Jej gry pozostaną w bibliotece."},
            {"Added to favorites", "Dodano do ulubionych"},
            {"Removed from favorites", "Usunięto z ulubionych"}, {"Removed from {0}", "Usunięto z „{0}”"},
            {"Collection created", "Utworzono kolekcję"}, {"Collection renamed", "Zmieniono nazwę kolekcji"},
            {"Collection deleted", "Usunięto kolekcję"},
            {"Enter a name with 1 to 24 characters.", "Wpisz nazwę o długości od 1 do 24 znaków."},
            {"A collection with this name already exists.", "Kolekcja o tej nazwie już istnieje."},
            {"You can create at most 32 collections.", "Możesz utworzyć najwyżej 32 kolekcje."},
            {"Favorites and collections could not be saved. Check the SD card.", "Nie udało się zapisać ulubionych i kolekcji. Sprawdź kartę SD."},
            {"The library view could not be saved. Check the SD card.", "Nie udało się zapisać widoku biblioteki. Sprawdź kartę SD."},
            {"No favorites yet. Press R3 on a game to add it.", "Nie ma jeszcze ulubionych. Naciśnij R3 na grze, aby ją dodać."},
            {"This collection is empty. Press L3 on a game in another view and choose Collections.", "Ta kolekcja jest pusta. Naciśnij L3 na grze w innym widoku i wybierz Kolekcje."},
            {"No game in this view matches the store filter.", "Żadna gra w tym widoku nie pasuje do filtra sklepu."},
            {"On", "Wł."}, {"Off", "Wył."}, {"None", "Brak"}
        }},
        {"zh-CN", {
            {"Selected server", "所选服务器"}, {"Next value", "下一个值"},
            {"Enable diagnostic logging for troubleshooting. Applies after saving.", "启用诊断日志以排查问题。保存后生效。"},
            {"Store", "商店"}, {"Library", "游戏库"}, {"Settings", "设置"}, {"My Library", "我的游戏库"},
            {"Search", "搜索"}, {"Close", "关闭"}, {"Cancel", "取消"}, {"Account", "账户"},
            {"Stream", "串流"}, {"Game", "游戏"}, {"Controls", "控制"}, {"Audio", "音频"},
            {"Storage", "存储"}, {"Interface", "界面"}, {"Language", "界面语言"},
            {"Choose the launcher language.", "选择应用界面语言。"}, {"CATEGORIES", "分类"},
            {"All changes saved", "所有更改已保存"}, {"Unsaved changes  |  X Save", "有未保存的更改  |  X 保存"},
            {"Quality profile", "画质预设"}, {"Preset", "预设"}, {"Resolution", "分辨率"},
            {"Frame rate", "帧率"}, {"Maximum bitrate", "最大码率"}, {"Diagnostics", "诊断"},
            {"Enabled", "已启用"}, {"Disabled", "已禁用"}, {"Stream audio", "串流音频"},
            {"Game language", "游戏语言"}, {"Controller layout", "手柄布局"},
            {"Connected account", "已连接账户"}, {"Quick sign-in", "快速登录"},
            {"Refresh", "刷新"}, {"Choose", "选择"}, {"Remove", "删除"},
            {"Sign in to GeForce NOW", "登录 GeForce NOW"}, {"Refresh library", "刷新游戏库"},
            {"Sign out", "退出登录"}, {"Play on GeForce NOW", "在 GeForce NOW 上游玩"}, {"In your library", "已在游戏库中"},
            {"NOW LOADING", "正在启动"}, {"Checking your NVIDIA account", "正在检查 NVIDIA 账户"},
            {"Waiting in queue...", "正在排队..."}, {"Preparing your cloud rig", "正在准备云端设备"},
            {"Cancel session", "取消会话"}, {"Choose how to sign in", "选择登录方式"},
            {"Welcome back", "欢迎回来"}, {"Login failed", "登录失败"},
            {"All", "全部"}, {"Favorites", "收藏"}, {"Favorite", "收藏"}, {"New collection", "新建合集"},
            {"New collection...", "新建合集..."}, {"Next view", "下一视图"}, {"Options", "选项"}, {"Page", "翻页"},
            {"Library options", "游戏库选项"}, {"Add to favorites", "添加到收藏"}, {"Remove from favorites", "从收藏中移除"},
            {"Collections", "合集"}, {"Collections...", "合集..."}, {"Remove from {0}", "从“{0}”中移除"},
            {"Rename {0}...", "重命名“{0}”..."}, {"Delete {0}", "删除“{0}”"}, {"Delete", "删除"}, {"Done", "完成"},
            {"Enter a collection name", "输入合集名称"}, {"Rename collection", "重命名合集"},
            {"Delete the collection \"{0}\"? Its games stay in your library.", "要删除合集“{0}”吗？其中的游戏仍会保留在游戏库中。"},
            {"Added to favorites", "已添加到收藏"}, {"Removed from favorites", "已从收藏中移除"},
            {"Removed from {0}", "已从“{0}”中移除"}, {"Collection created", "合集已创建"},
            {"Collection renamed", "合集已重命名"}, {"Collection deleted", "合集已删除"},
            {"Enter a name with 1 to 24 characters.", "请输入 1 到 24 个字符的名称。"},
            {"A collection with this name already exists.", "已存在同名合集。"},
            {"You can create at most 32 collections.", "最多可以创建 32 个合集。"},
            {"Favorites and collections could not be saved. Check the SD card.", "无法保存收藏和合集。请检查 SD 卡。"},
            {"The library view could not be saved. Check the SD card.", "无法保存游戏库视图。请检查 SD 卡。"},
            {"No favorites yet. Press R3 on a game to add it.", "还没有收藏。在游戏上按 R3 即可添加。"},
            {"This collection is empty. Press L3 on a game in another view and choose Collections.", "此合集为空。请在其他视图中的游戏上按 L3，然后选择“合集”。"},
            {"No game in this view matches the store filter.", "此视图中没有符合商店筛选条件的游戏。"}, {"On", "开"},
            {"Off", "关"}, {"None", "无"}
        }}
    };

    const auto found = dictionaries.find(code);
    return found == dictionaries.end() ? empty : found->second;
}

} // namespace

const std::vector<InterfaceLanguageOption>& InterfaceLanguageOptions()
{
    static const std::vector<InterfaceLanguageOption> options = {
        {"en", "English"}, {"zh-CN", "简体中文"}, {"es", "Español"},
        {"ru", "Русский"}, {"it", "Italiano"}, {"fr", "Français"},
        {"pl", "Polski"}, {"uk", "Українська"},
    };
    return options;
}

bool IsSupportedInterfaceLanguage(const std::string& code)
{
    const auto& options = InterfaceLanguageOptions();
    return std::any_of(options.begin(), options.end(), [&code](const auto& option) {
        return option.code == code;
    });
}

std::string InterfaceLanguageLabel(const std::string& code)
{
    const auto& options = InterfaceLanguageOptions();
    const auto found = std::find_if(options.begin(), options.end(), [&code](const auto& option) {
        return option.code == code;
    });
    return found == options.end() ? std::string("English") : found->label;
}

void SetInterfaceLanguage(const std::string& code)
{
    g_language = IsSupportedInterfaceLanguage(code) ? code : "en";
}

const std::string& GetInterfaceLanguage()
{
    return g_language;
}

std::string Tr(const std::string& english)
{
    if (g_language == "en" || english.empty())
        return english;
    const auto& dictionary = DictionaryFor(g_language);
    const auto found = dictionary.find(english);
    return found == dictionary.end() ? english : found->second;
}

std::string Tr(const char* english)
{
    return Tr(english ? std::string(english) : std::string {});
}

std::string TrFormat(const std::string& english, const std::vector<std::string>& values)
{
    std::string result = Tr(english);
    for (size_t index = 0; index < values.size(); ++index)
    {
        const std::string marker = "{" + std::to_string(index) + "}";
        size_t position = 0;
        while ((position = result.find(marker, position)) != std::string::npos)
        {
            result.replace(position, marker.size(), values[index]);
            position += values[index].size();
        }
    }
    return result;
}

} // namespace opennow
