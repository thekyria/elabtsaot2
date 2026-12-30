// Starts the Sentry SDK and then crashes on purpose (see CMakeLists.txt).
//
//   crash-probe <access-violation|abort|exception> <database folder> [release]
//
// The SDK reads the project key from the environment variable SENTRY_DSN.
// Without one, nothing is sent and the crash dump stays in the database folder.
//
// A crash dump contains the environment variables of the program: do not run
// this with secrets in them and then publish the crash dump.

#include <sentry.h>

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

// volatile, so that the compiler cannot see the crash coming and remove it
int* volatile nowhere = nullptr;

[[gnu::noinline]] int crashNow(std::string const& kind){
  if (kind == "abort")
    std::abort();
  if (kind == "exception")
    throw std::runtime_error("crash probe");
  *nowhere = 42; // the access violation
  return 1;
}

// A caller, to see that the rest of the stack is found too. It uses the result,
// so that the call is not a tail call, which would leave no trace of it.
[[gnu::noinline]] int probeCaller(std::string const& kind){
  int const result = crashNow(kind);
  std::cerr << "crash-probe: still running" << std::endl;
  return result + 1;
}

} // namespace

int main(int argc, char* argv[]){
  if (argc < 3) {
    std::cerr << "usage: crash-probe <access-violation|abort|exception> "
                 "<database folder> [release]" << std::endl;
    return 2;
  }

  sentry_options_t* options = sentry_options_new();
  sentry_options_set_database_path(options, argv[2]);
  sentry_options_set_release(options, argc > 3 ? argv[3] : "crash-probe");
  sentry_options_set_environment(options, "ci");
  sentry_options_set_auto_session_tracking(options, 0);
  // Keep the process until its crash report is sent, so that CI can wait for it
  sentry_options_set_crashpad_wait_for_upload(options, 1);
  sentry_options_set_debug(options, 1);
  if (sentry_init(options) != 0) {
    std::cerr << "crash-probe: the Sentry SDK did not start" << std::endl;
    return 3;
  }
  sentry_set_tag("probe", argv[1]);

  return probeCaller(argv[1]);
}
