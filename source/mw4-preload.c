/*
 * mw4-preload.so: loaded into the game's processes by mw4-launch (LD_PRELOAD).
 *
 * 1. Lets bin/codpatch patch the game when Proton runs it on the host system
 *    (a plain "proton run", no Steam Runtime). With kernel.yama.ptrace_scope=1,
 *    the default on many distributions, a process may only attach to its own
 *    descendants, plus one process it names with prctl(PR_SET_PTRACER). Wine
 *    uses that one name for its wineserver, and codpatch runs beside the game,
 *    so codpatch is refused ("required export missing"). Outside a container,
 *    this turns Wine's PR_SET_PTRACER into PR_SET_PTRACER_ANY: wineserver and
 *    codpatch can both attach, as with ptrace_scope=0 for these processes only.
 *    Inside the Steam Runtime (/run/host exists) nothing changes: it runs the
 *    game in a user namespace, where codpatch is allowed already.
 *    Only when mw4-launch sets MW4_ALLOW_PTRACE=1.
 *
 * 2. Lets the game download its HD textures without IPv6. The game looks up the
 *    texture CDN for IPv6 only. Without IPv6, the answer is an IPv4 address
 *    written as ::ffff:a.b.c.d, and Wine, like Windows, creates IPv6 sockets
 *    with IPV6_V6ONLY set, so connect() to that address fails and no texture is
 *    ever downloaded. When a connect() targets such an address on a V6ONLY
 *    socket, this clears IPV6_V6ONLY first, so the connection goes out over
 *    IPv4. Every other connect() is left as it is. Wine connects sockets from
 *    the wineserver process, which loads this library too. MW4_NO_NET_FIX=1
 *    turns this part off.
 *
 * It only uses symbols every glibc has, and calls the system calls directly,
 * so it works inside any Steam Runtime.
 *
 * Build: gcc -O2 -shared -fPIC -fno-stack-protector -o bin/mw4-preload.so source/mw4-preload.c
 */
#define _GNU_SOURCE
#include <netinet/in.h>
#include <stdarg.h>
#include <stdlib.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <sys/syscall.h>
#include <unistd.h>

#ifndef PR_SET_PTRACER
#define PR_SET_PTRACER 0x59616d61
#endif
#ifndef PR_SET_PTRACER_ANY
#define PR_SET_PTRACER_ANY ((unsigned long)-1)
#endif

static int net_fix = 1;
static int ptrace_any;

__attribute__((constructor))
static void mw4_preload_init(void)
{
    const char *allow = getenv("MW4_ALLOW_PTRACE");

    if (allow && allow[0] == '1' && access("/run/host", F_OK) != 0)
    {
        ptrace_any = 1;
        syscall(SYS_prctl, PR_SET_PTRACER, PR_SET_PTRACER_ANY, 0UL, 0UL, 0UL);
    }
    if (getenv("MW4_NO_NET_FIX"))
        net_fix = 0;
}

int prctl(int option, ...)
{
    unsigned long arg2, arg3, arg4, arg5;
    va_list args;

    va_start(args, option);
    arg2 = va_arg(args, unsigned long);
    arg3 = va_arg(args, unsigned long);
    arg4 = va_arg(args, unsigned long);
    arg5 = va_arg(args, unsigned long);
    va_end(args);

    if (ptrace_any && option == PR_SET_PTRACER)
        arg2 = PR_SET_PTRACER_ANY;
    return syscall(SYS_prctl, option, arg2, arg3, arg4, arg5);
}

int connect(int fd, const struct sockaddr *addr, socklen_t len)
{
    if (net_fix && addr && addr->sa_family == AF_INET6 && len >= sizeof(struct sockaddr_in6))
    {
        const struct sockaddr_in6 *in6 = (const struct sockaddr_in6 *)addr;
        int v6only = 0;
        socklen_t size = sizeof(v6only);

        if (IN6_IS_ADDR_V4MAPPED(&in6->sin6_addr)
                && getsockopt(fd, IPPROTO_IPV6, IPV6_V6ONLY, &v6only, &size) == 0 && v6only)
        {
            v6only = 0;
            setsockopt(fd, IPPROTO_IPV6, IPV6_V6ONLY, &v6only, sizeof(v6only));
        }
    }
    return syscall(SYS_connect, fd, addr, len);
}
