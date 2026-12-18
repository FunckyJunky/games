// fk_main.cpp - starts one PICO-8 cart with fake-08 on the FunKey S.
//   fkp8 [cart.p8.png]   a relative cart name is looked up next to the program (inside the OPK);
//                        with no name, the first .p8.png / .p8 there.
// On lid close the cart's saves are written and Instant Play restarts the game on reopen.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>
#include <dirent.h>

#include <string>

#include "../fake08/source/vm.h"
#include "../fake08/source/logger.h"
#include "../fake08/source/host.h"
#include "../fake08/source/hostVmShared.h"

bool fk_lid_closed();

static std::string exe_dir(const char *argv0)
{
    char buf[PATH_MAX];
    ssize_t n = readlink("/proc/self/exe", buf, sizeof buf - 1);
    std::string p = n > 0 ? std::string(buf, (size_t)n) : std::string(argv0);
    size_t s = p.rfind('/');
    return s == std::string::npos ? std::string(".") : p.substr(0, s);
}

static std::string first_cart(const std::string &dir)
{
    std::string best;
    DIR *d = opendir(dir.c_str());
    if (!d) return best;
    struct dirent *e;
    while ((e = readdir(d))) {
        std::string n = e->d_name;
        bool png = n.size() > 7 && n.compare(n.size() - 7, 7, ".p8.png") == 0;
        bool p8 = n.size() > 3 && n.compare(n.size() - 3, 3, ".p8") == 0;
        if ((png || p8) && (best.empty() || n < best)) best = n;
    }
    closedir(d);
    return best;
}

int main(int argc, char *argv[])
{
    std::string dir = exe_dir(argv[0]);
    std::string cart = argc > 1 ? argv[1] : first_cart(dir);
    if (cart.empty()) { fprintf(stderr, "no cart next to %s\n", dir.c_str()); return 1; }
    if (cart[0] != '/') {
        std::string here = dir + "/" + cart;
        if (access(here.c_str(), R_OK) == 0) cart = here;
        else {
            char cwd[PATH_MAX];
            if (getcwd(cwd, sizeof cwd)) cart = std::string(cwd) + "/" + cart;
        }
    }

    Host *host = new Host(240, 240);
    PicoRam *memory = new PicoRam();
    memory->Reset();
    Audio *audio = new Audio(memory);
    Logger_Initialize(host->logFilePrefix());
    Vm *vm = new Vm(host, memory, nullptr, nullptr, audio);

    host->setUpPaletteColors();
    host->oneTimeSetup(audio);
    host->setTargetFps(60);
    vm->SetCartList(host->listcarts());

    if (!vm->LoadCart(cart, true)) fprintf(stderr, "could not load %s\n", cart.c_str());
    vm->vm_run();
    vm->GameLoop();

    bool lid = fk_lid_closed();
    vm->CloseCart();                 // writes the cart's saves
    host->oneTimeCleanup();
    sync();

#ifdef FUNKEY
    if (lid) {
        if (system("keymap default")) { }
        execlp("instant_play", "instant_play", "save", argv[0], argc > 1 ? argv[1] : (char *)NULL, (char *)NULL);
        execlp("powerdown", "powerdown", "now", (char *)NULL);
    }
#else
    (void)lid;
#endif
    fflush(stdout);
    _exit(0);   // no destructors: the VM and audio objects are not safe to tear down in any order
}
