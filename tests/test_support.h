#pragma once
// Helpers shared by terminal_tests.cpp and dashboard_tests.cpp: checks, temporary folders,
// small file helpers, and running the real programs as child processes (POSIX: fork, exec, pipes).

#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cerrno>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace testkit {

inline void expect(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

inline bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

inline bool startsWith(const std::string& text, const std::string& prefix) {
    return text.compare(0, prefix.size(), prefix) == 0;
}

inline bool endsWith(const std::string& text, const std::string& suffix) {
    return text.size() >= suffix.size() && text.compare(text.size() - suffix.size(), suffix.size(), suffix) == 0;
}

// Number of non-overlapping copies of part in text.
inline int countOf(const std::string& text, const std::string& part) {
    int count = 0;
    for (std::size_t at = text.find(part); at != std::string::npos; at = text.find(part, at + part.size())) {
        ++count;
    }
    return count;
}

inline std::string join(const std::vector<std::string>& lines) {
    std::string text;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        text += (i == 0 ? "" : "\n") + lines[i];
    }
    return text;
}

inline std::string readFile(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    return text.str();
}

inline void writeFile(const fs::path& path, const std::string& text) {
    std::ofstream out(path, std::ios::binary);
    out << text;
    expect(static_cast<bool>(out), "Could not write " + path.string());
}

// The project root, found from the program under test (build/<program> -> project root).
inline fs::path projectRoot(const fs::path& program) {
    return program.parent_path().parent_path();
}

// A new empty folder in the system temporary folder. The destructor deletes it and everything in it.
class TempDir {
public:
    explicit TempDir(const std::string& prefix) {
        std::string pattern = (fs::temp_directory_path() / (prefix + "XXXXXX")).string();
        std::vector<char> buffer(pattern.begin(), pattern.end());
        buffer.push_back('\0');
        expect(mkdtemp(buffer.data()) != nullptr, "Could not create a temporary folder");
        path_ = buffer.data();
    }
    ~TempDir() {
        std::error_code ignored;
        fs::remove_all(path_, ignored);
    }
    TempDir(const TempDir&) = delete;
    TempDir& operator=(const TempDir&) = delete;

    const fs::path& path() const { return path_; }

private:
    fs::path path_;
};

// A started child process and the read ends of its output and error pipes.
struct Process {
    pid_t pid;
    int out;
    int err;
};

struct RunResult {
    int exitCode;
    std::string out;
    std::string err;
};

// Starts command[0] inside folder with standard input read from inputFile.
// limitFileSize makes any file the child writes fail after 8 bytes, which forces a failed save.
inline Process startProgram(const std::vector<std::string>& command, const fs::path& folder,
                            const fs::path& inputFile, bool limitFileSize) {
    int outPipe[2];
    int errPipe[2];
    expect(pipe(outPipe) == 0 && pipe(errPipe) == 0, "Could not create pipes");
    const pid_t pid = fork();
    expect(pid >= 0, "Could not start a child process");
    if (pid == 0) {
        // Child: connect input and output, move into the folder, then become the program.
        const int input = open(inputFile.c_str(), O_RDONLY);
        if (input < 0 || chdir(folder.c_str()) != 0) {
            _exit(127);
        }
        dup2(input, STDIN_FILENO);
        dup2(outPipe[1], STDOUT_FILENO);
        dup2(errPipe[1], STDERR_FILENO);
        close(input);
        close(outPipe[0]);
        close(outPipe[1]);
        close(errPipe[0]);
        close(errPipe[1]);
        if (limitFileSize) {
            signal(SIGXFSZ, SIG_IGN);  // Report a write error instead of killing the program
            rlimit limit{8, 8};
            setrlimit(RLIMIT_FSIZE, &limit);
        }
        alarm(20);  // A program that hangs is stopped after 20 seconds
        std::vector<char*> arguments;
        for (const std::string& part : command) {
            arguments.push_back(const_cast<char*>(part.c_str()));
        }
        arguments.push_back(nullptr);
        execv(arguments[0], arguments.data());
        _exit(127);
    }
    close(outPipe[1]);
    close(errPipe[1]);
    return {pid, outPipe[0], errPipe[0]};
}

// Reads both pipes until the child closes them, then waits for its exit code.
// Reading both at once (poll) avoids a deadlock if the child fills one pipe.
inline RunResult finishProgram(const Process& process) {
    RunResult result{-1, "", ""};
    pollfd pipes[2] = {{process.out, POLLIN, 0}, {process.err, POLLIN, 0}};
    std::string* targets[2] = {&result.out, &result.err};
    int remaining = 2;
    char buffer[4096];
    while (remaining > 0) {
        if (poll(pipes, 2, -1) < 0) {
            if (errno == EINTR) {
                continue;
            }
            break;
        }
        for (int i = 0; i < 2; ++i) {
            if (pipes[i].fd < 0 || pipes[i].revents == 0) {
                continue;
            }
            const ssize_t got = read(pipes[i].fd, buffer, sizeof buffer);
            if (got > 0) {
                targets[i]->append(buffer, static_cast<std::size_t>(got));
            } else if (got == 0 || errno != EINTR) {
                close(pipes[i].fd);
                pipes[i].fd = -1;  // poll skips negative descriptors
                --remaining;
            }
        }
    }
    int status = 0;
    waitpid(process.pid, &status, 0);
    result.exitCode = WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
    return result;
}

// Runs a program to completion with the given text as its standard input.
inline RunResult runProgram(const std::vector<std::string>& command, const fs::path& folder,
                            const std::string& input, bool limitFileSize = false) {
    TempDir inputFolder("incident-desk-input-");
    const fs::path inputFile = inputFolder.path() / "input.txt";
    writeFile(inputFile, input);
    return finishProgram(startProgram(command, folder, inputFile, limitFileSize));
}

}  // namespace testkit
