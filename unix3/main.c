#define _XOPEN_SOURCE 700
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <openssl/evp.h>
#include <limits.h>

#define MAX_FILE 10000
struct file_info{
    char *path;
    unsigned char hash[32];
    struct stat st;
};
struct file_info files[MAX_FILE];
int count = 0;
int get_hash(const char *path, unsigned char *hash){
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    EVP_MD_CTX *ctx = EVP_MD_CTX_new();
    unsigned char buf[4096];
    unsigned int len;
    size_t n;
    int ok = ctx && EVP_DigestInit_ex(ctx, EVP_sha256(), NULL);
    while(ok && (n = fread(buf, 1, sizeof(buf), f)) > 0){
        ok = EVP_DigestUpdate(ctx, buf, n);
    }
    if (ok && !ferror(f)) ok = EVP_DigestFinal_ex(ctx, hash, &len) && len == 32;
    else ok = 0;
    EVP_MD_CTX_free(ctx);
    fclose(f);
    if(ok){
        return 0;
    } else {
        return -1;
    }
}
int scan(const char *dir){
    DIR *d = opendir(dir);
    if (!d){
        perror(dir);
        return -1;
    }
    struct dirent *entry;
    int result = 0;
    while ((entry = readdir(d))!=NULL){
        if(!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, ".."))continue;
        char path[PATH_MAX];
        struct stat st;
        if(snprintf(path, sizeof(path), "%s/%s", dir, entry->d_name) >= (int)sizeof(path)){
            result = -1;
            break;
        }
        if(lstat(path, &st) == -1){
            perror(path);
            result = -1;
            break;
        }
        if(S_ISDIR(st.st_mode)){
            if(scan(path) == -1){
                result = -1;
                break;
            }
        } else if(S_ISREG(st.st_mode)){
            if(count >= MAX_FILE || get_hash(path, files[count].hash) == -1){
                result = -1;
                break;
            }
            files[count].path = strdup(path);
            if(!files[count].path){
                result = -1;
                break;
            }
            files[count].st = st;
            count++;
        }
    }
    closedir(d);
    return result;
}
int same_content(const char *a, const char *b){
    FILE *f = fopen(a, "rb");
    FILE *g = fopen(b, "rb");
    int same = 0;
    unsigned char buf_a[4096], buf_b[4096];
    if(f && g){
        while(1){
            size_t n_a = fread(buf_a, 1, sizeof(buf_a), f);
            size_t n_b = fread(buf_b, 1, sizeof(buf_b), g);
            if(ferror(f) || ferror(g) || n_a != n_b || memcmp(buf_a, buf_b, n_a)) break;
            if(n_a == 0) {
                same = 1;
                break;
            }
        }
    }
    if (f) fclose(f);
    if (g) fclose(g);
    return same;
}
int replace_file(const char *src, const char *dst){
    char tmp[PATH_MAX];
    if(snprintf(tmp, sizeof(tmp), "%s.dedup-XXXXXX", dst) >= (int)sizeof(tmp)) return -1;
    if(!mkdtemp(tmp)) return -1;
    char name[PATH_MAX];
    if(snprintf(name, sizeof(name), "%s/link", tmp) >= (int)sizeof(name)) return -1;
    int result = -1;
    if(link(src, name) == 0){
        result = rename(name, dst);
        if(result == -1) unlink(name);
    }
    rmdir(tmp);
    return result;
}
int main(int argc, char **argv){
    if(argc != 2){
        printf("Введите путь к директории\n");
        return 1;
    }
    if(scan(argv[1]) == -1){
        fprintf(stderr, "Ошибка при сканировании\n");
        return 1;
    }
    printf("Найдено %d файлов\n", count);
    int result = 0;
    for(int i = 0; i<count; i++){
        for(int j = 0; j<i; j++){
            if(files[i].st.st_dev!=files[j].st.st_dev || files[i].st.st_size != files[j].st.st_size ||
            memcmp(files[i].hash, files[j].hash, 32)) continue;
            if(files[i].st.st_ino==files[j].st.st_ino) break;
            if(!same_content(files[i].path, files[j].path)) continue;
            if(replace_file(files[j].path, files[i].path) == -1){
                perror(files[i].path);
                result = 1;
            }else{
                printf("%s -> %s\n", files[i].path, files[j].path);
                files[i].st = files[j].st;
            }
            break;
        }
    }
    for(int i=0; i<count; i++) free(files[i].path);
    return result;
}