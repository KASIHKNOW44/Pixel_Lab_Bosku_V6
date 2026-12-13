#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>
#include "zygisk.hpp"

class PixelSpoof : public zygisk::ModuleBase {
public:
    void onLoad(zygisk::Api *a, JNIEnv *e) override { api = a; env = e; }
    void preServerSpecialize(zygisk::ServerSpecializeArgs *) override {
        api->setOption(zygisk::DLCLOSE_MODULE_LIBRARY);
    }
    void preAppSpecialize(zygisk::AppSpecializeArgs *args) override {
        // tanpa hook, jadi library selalu aman dilepas
        api->setOption(zygisk::DLCLOSE_MODULE_LIBRARY);
        if (!args->nice_name) return;
        const char *raw = env->GetStringUTFChars(args->nice_name, nullptr);
        if (!raw) return;
        char pkg[256];
        snprintf(pkg, sizeof pkg, "%s", raw);
        env->ReleaseStringUTFChars(args->nice_name, raw);
        if (char *c = strchr(pkg, ':')) *c = 0;   // sub-proses ikut aplikasinya

        int dir = api->getModuleDir();
        if (dir < 0) return;
        int fd = openat(dir, "apps.conf", O_RDONLY | O_CLOEXEC);
        close(dir);   // jangan tinggalkan fd folder modul di proses aplikasi
        if (fd < 0) return;
        FILE *f = fdopen(fd, "r");
        if (!f) { close(fd); return; }
        char line[512];
        while (fgets(line, sizeof line, f)) {      // pkg|codename|model
            line[strcspn(line, "\r\n")] = 0;
            char *dev = strchr(line, '|');
            if (!dev) continue;
            *dev++ = 0;
            char *model = strchr(dev, '|');
            if (!model || strcmp(line, pkg) != 0) continue;
            *model++ = 0;
            apply(dev, model);
            break;
        }
        fclose(f);
    }
private:
    zygisk::Api *api = nullptr;
    JNIEnv *env = nullptr;
    void set(jclass cls, const char *name, const char *value) {
        jfieldID id = env->GetStaticFieldID(cls, name, "Ljava/lang/String;");
        if (!id) { env->ExceptionClear(); return; }
        jstring s = env->NewStringUTF(value);
        env->SetStaticObjectField(cls, id, s);
        env->DeleteLocalRef(s);
    }
    void apply(const char *dev, const char *model) {
        jclass b = env->FindClass("android/os/Build");
        if (!b) { env->ExceptionClear(); return; }
        set(b, "MANUFACTURER", "Google");
        set(b, "BRAND", "google");
        set(b, "MODEL", model);
        set(b, "DEVICE", dev);
        set(b, "PRODUCT", dev);
        env->DeleteLocalRef(b);
    }
};
REGISTER_ZYGISK_MODULE(PixelSpoof)
