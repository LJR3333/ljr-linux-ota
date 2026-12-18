/* Ubuntu: make test-health。只模拟外设检查，保留真实状态解析和保存逻辑。 */
#define main health_program_main
#include "health_check.c"
#undef main
#include <stdlib.h>

static int failure, calls;
int check_state_mount(char slot) { (void)slot; return -1; }
int check_rootfs(char slot) { (void)slot; calls++; return failure == 1 ? -1 : 0; }
int check_storage(void) { calls++; return failure == 2 ? -1 : 0; }
int check_service(const char *name) { (void)name; calls++; return failure == 3 ? -1 : 0; }

int main(void)
{
    struct scenario {
        char slot;
        const char *before;
        int fail_at, status, checks;
        const char *after;
    } cases[] = {
        {'A',"A-0\n",0,0,0,"A-0\n"},
        {'B',"B-0\n",0,0,0,"B-0\n"},
        {'B',"AB1\n",0,0,2,"B-0\n"},
        {'B',"AB0\n",0,0,2,"B-0\n"},
        {'A',"BA1\n",0,0,2,"A-0\n"},
        {'A',"B-0\n",0,1,0,"B-0\n"},
        {'A',"AB1\n",0,1,0,"AB1\n"},
        {'B',"AB1\n",1,1,1,"AB1\n"},
        {'B',"AB0\n",2,1,2,"AB0\n"},
        {'B',"AB0\n",3,1,3,"AB0\n"},
        {'B',"AA1\n",0,1,0,"AA1\n"},
        {'B',"AB9\n",0,1,0,"AB9\n"}
    };
    char path[] = "health-test-XXXXXX";
    int fd = mkstemp(path);
    if (fd < 0 || close(fd)) return 1;
    size_t count = sizeof(cases)/sizeof(cases[0]);
    for (size_t i = 0; i < count; i++) {
        struct scenario t = cases[i];
        FILE *fp = fopen(path, "wb");
        if (!fp || fwrite(t.before, 1, 4, fp) != 4 || fclose(fp)) goto bad;
        failure = t.fail_at;
        calls = 0;
        int status = process_boot(t.slot, path, failure == 3 ? "demo" : NULL);
        char buf[5];
        fp = fopen(path, "rb");
        if (!fp || fread(buf, 1, sizeof(buf), fp) != 4 || fclose(fp)) goto bad;
        if (status != t.status || calls != t.checks || memcmp(buf, t.after, 4)) {
            fprintf(stderr, "FAIL case %zu\n", i + 1);
            goto bad;
        }
    }
    unlink(path);
    printf("PASS: %zu/%zu\n", count, count);
    return 0;
bad:
    unlink(path);
    return 1;
}
