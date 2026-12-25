#ifndef KYTY_STREAMING_SESSION_ENV_H
#define KYTY_STREAMING_SESSION_ENV_H
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace Streaming {

enum class SessionSocketSource { None, Mygs, ProtocolMismatch };

struct SessionSocketChoice {
	const char*         path   = nullptr; // Null unless a usable socket was chosen.
	SessionSocketSource source = SessionSocketSource::None;
};

[[nodiscard]] inline SessionSocketChoice SelectSessionSocket(const char* mygs_socket,
                                                             const char* mygs_protocol) noexcept {
	if (mygs_socket == nullptr || *mygs_socket == '\0') return {};
	// Every MyGS host sets 2; the descriptor-free v1 hello works under 1 and 2.
	if (mygs_protocol != nullptr &&
	    (std::strcmp(mygs_protocol, "1") == 0 || std::strcmp(mygs_protocol, "2") == 0))
		return {mygs_socket, SessionSocketSource::Mygs};
	return {nullptr, SessionSocketSource::ProtocolMismatch};
}

// The one environment lookup for every read site. Logs a protocol mismatch once.
[[nodiscard]] inline SessionSocketChoice SessionSocketFromEnvironment() noexcept {
	const auto choice = SelectSessionSocket(std::getenv("MSS_SESSION_SOCKET"), std::getenv("MSS_SESSION_PROTOCOL"));
	if (choice.source == SessionSocketSource::ProtocolMismatch) {
		static std::atomic_flag logged = ATOMIC_FLAG_INIT;
		if (!logged.test_and_set(std::memory_order_relaxed))
			std::fprintf(stderr, "Session socket ignored: expected MSS_SESSION_PROTOCOL=1 or 2\n");
	}
	return choice;
}

// Session socket path, or null when none is usable.
[[nodiscard]] inline const char* SessionSocket() noexcept {
	return SessionSocketFromEnvironment().path;
}

// F2 / Shift+F2 do nothing during a MyGS session. The client draws its own overlay.
[[nodiscard]] inline constexpr bool
OverlayToggleAllowed(const SessionSocketChoice& choice) noexcept {
	return choice.source != SessionSocketSource::Mygs;
}

} // namespace Streaming
#endif
