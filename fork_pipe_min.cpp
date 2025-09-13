#include <iostream>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <cstdlib>
#include <ctime>

int main() {
    int arr[20];
    std::srand(static_cast<unsigned>(std::time(nullptr)));
    for (int i = 0; i < 20; ++i) arr[i] = std::rand() % 100;

    int fds[2];
    if (pipe(fds) == -1) {
        std::cerr << "pipe failed\n";
        return 1;
    }

    pid_t pid = fork();
    if (pid < 0) {
        std::cerr << "fork failed\n";
        return 1;
    }

    if (pid == 0) {
        // child, find min in second half [10..19], send to parent
        close(fds[0]);
        int childMin = arr[10];
        for (int i = 11; i < 20; ++i) if (arr[i] < childMin) childMin = arr[i];
        std::cout << "Child PID " << static_cast<long>(getpid())
                  << ", min of second half = " << childMin << std::endl;
        if (write(fds[1], &childMin, sizeof(childMin)) != sizeof(childMin)) {
            std::cerr << "child write failed\n";
        }
        close(fds[1]);
        _exit(0);
    } else {
        // parent, find min in first half [0..9], read child's min, print final
        close(fds[1]);
        int parentMin = arr[0];
        for (int i = 1; i < 10; ++i) if (arr[i] < parentMin) parentMin = arr[i];
        std::cout << "Parent PID " << static_cast<long>(getpid())
                  << ", min of first half = " << parentMin << std::endl;

        int childMin = 0;
        ssize_t n = read(fds[0], &childMin, sizeof(childMin));
        if (n != sizeof(childMin)) {
            std::cerr << "parent read failed\n";
            childMin = parentMin;
        }
        close(fds[0]);
        waitpid(pid, nullptr, 0);

        int overallMin = (parentMin < childMin) ? parentMin : childMin;
        std::cout << "Minimum of the whole array = " << overallMin << std::endl;
    }
    return 0;
}
