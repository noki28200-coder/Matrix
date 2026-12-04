#include "loginpassword.h"
#ifdef Q_OS_MACOS
#include <Security/Security.h>
#endif

bool usesLocalKeychain(const QString &host, int port, const QString &database, const QString &user)
{
#ifdef Q_OS_MACOS
    return (host == "127.0.0.1" || host == "localhost") && port == 3306 &&
           database == "matrix_game" && user == "matrix_app";
#else
    return false;
#endif
}

bool readLocalPassword(QString &password, QString &error)
{
#ifdef Q_OS_MACOS
    const void *keys[] = {kSecClass, kSecAttrService, kSecAttrAccount, kSecReturnData};
    const void *values[] = {kSecClassGenericPassword, CFSTR("Matrix Game Solver MySQL"),
                            CFSTR("matrix_app"), kCFBooleanTrue};
    CFDictionaryRef query = CFDictionaryCreate(nullptr, keys, values, 4,
                                               &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFTypeRef item = nullptr;
    OSStatus status = SecItemCopyMatching(query, &item);
    CFRelease(query);
    if (status == errSecSuccess && item && CFGetTypeID(item) == CFDataGetTypeID()) {
        auto data = static_cast<CFDataRef>(item);
        password = QString::fromUtf8(reinterpret_cast<const char *>(CFDataGetBytePtr(data)),
                                     CFDataGetLength(data));
    }
    if (item) CFRelease(item);
    if (!password.isEmpty()) return true;
    if (status == errSecItemNotFound)
        error = QStringLiteral("В Связке ключей не найдена запись «Matrix Game Solver MySQL». Введите пароль matrix_app вручную.");
    else
        error = QStringLiteral("Не удалось прочитать пароль из Связки ключей. Разрешите приложению доступ или введите пароль matrix_app вручную.");
#else
    error = QStringLiteral("Введите пароль MySQL.");
#endif
    return false;
}
