#include <pwd.h>
#include <unistd.h>

#include <cstdlib>

extern "C" passwd* getpwuid(uid_t user)
{
    static char name[] = "zener-test";
    static char empty[] = "";
    static passwd entry{};
    entry.pw_name = name;
    entry.pw_passwd = empty;
    entry.pw_uid = user;
    entry.pw_gid = getgid();
    entry.pw_gecos = empty;
    entry.pw_dir = std::getenv("ZENER_TEST_PASSWORD_HOME");
    entry.pw_shell = empty;
    return &entry;
}
