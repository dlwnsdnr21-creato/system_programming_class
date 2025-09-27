#include <stdio.h>    // printf, fprintf, perror
#include <stdlib.h>   // exit, EXIT_FAILURE
#include <unistd.h>   // read, write, close
#include <fcntl.h>    // open, O_RDONLY, O_WRONLY, O_CREAT, O_TRUNC
#include <dirent.h>   // opendir, readdir, closedir, DIR, struct dirent
#include <sys/types.h> // open, O_RDONLY, O_WRONLY
#include <string.h>   // strlen, strstr (or similar for extension check)

// 버퍼 사이즈 정의 (read/write 시 사용)
#define BUFFER_SIZE 1

/**
 * 주어진 파일 이름이 ".txt"로 끝나는지 확인하는 헬퍼 함수
 * @param filename 확인할 파일 이름
 * @return .txt로 끝나면 1, 아니면 0
 */
int is_txt_file(const char *filename) {
    // 파일 이름이 최소 4글자(.txt 포함)인지 확인
    int len = strlen(filename);
    if (len < 4) {
        return 0;
    }
    // 끝 4글자가 ".txt"와 일치하는지 확인
    return (strcmp(filename + len - 4, ".txt") == 0);
}

int main(int argc, char *argv[]) {
    // 1. 인자 수 확인
    if (argc != 3) {
        fprintf(stderr, "사용법: %s <source_directory> <output_file>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    const char *source_dir_path = argv[1];
    const char *output_file_path = argv[2];
    DIR *dirp = NULL;
    struct dirent *dp;
    int output_fd = -1;
    int input_fd = -1;
    char buffer[BUFFER_SIZE];
    ssize_t bytes_read;
    char full_path[1024];

    output_fd = open(output_file_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (output_fd == -1) {
        perror("결과 파일 열기 오류");
        exit(EXIT_FAILURE);
    }

    dirp = opendir(source_dir_path);
    if (dirp == NULL) {
        perror("원본 디렉터리 열기 오류");
        close(output_fd);
        exit(EXIT_FAILURE);
    }

    while ((dp = readdir(dirp)) != NULL) {
        if (strcmp(dp->d_name, ".") == 0 || strcmp(dp->d_name, "..") == 0) {
            continue;
        }

        if (is_txt_file(dp->d_name)) {
            snprintf(full_path, sizeof(full_path), "%s/%s", source_dir_path, dp->d_name);

            printf("  -> 처리 중인 파일: %s\n", full_path);

            input_fd = open(full_path, O_RDONLY);
            if (input_fd == -1) {
                perror("원본 .txt 파일 열기 오류");
                continue;
            }

            while ((bytes_read = read(input_fd, buffer, BUFFER_SIZE)) > 0) {
                if (buffer[0] != ' ' && buffer[0] != '\n' && buffer[0] != '\t' && buffer[0] != '\r') {

                    if (write(output_fd, buffer, bytes_read) != bytes_read) {
                        perror("결과 파일 쓰기 오류");
                        close(input_fd);
                        close(output_fd);
                        closedir(dirp);
                        exit(EXIT_FAILURE);
                    }
                }
            }

            if (bytes_read == -1) {
                perror("원본 파일 읽기 오류");
            }


            close(input_fd);
        }
    }


    if (dirp) {
        closedir(dirp);
    }
    if (output_fd != -1) {
        close(output_fd);
    }

    printf("모든 .txt 파일의 내용 공백을 제거 '%s'후 병합완료.\n", output_file_path);

    return 0;
}
