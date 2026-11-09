"""Exercise the actual deferred MQTT callback with a host protocol double."""

from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


class DeferredMqttCloseTests(unittest.TestCase):
    def test_goodbye_cannot_close_a_replacement_session(self):
        compiler = shutil.which("c++") or shutil.which("clang++") or shutil.which("g++")
        if not compiler:
            self.skipTest("A host C++17 compiler is required")
        root = Path(__file__).resolve().parents[2]
        source = (root / "main/protocols/mqtt_protocol.cc").read_text()
        goodbye = source.index('strcmp(type->valuestring, "goodbye")')
        scheduled = source.index(".Schedule(", goodbye)
        start = source.index("[", scheduled)
        body = source.index("{", start)
        depth = 1
        end = body + 1
        while depth:
            depth += (source[end] == "{") - (source[end] == "}")
            end += 1
        # Execute production code itself, rather than duplicating its comparison.
        callback = source[start:end]
        harness = r'''
#include <cassert>
#include <functional>
#include <memory>
#include <string>
struct ProtocolDouble {
    std::string session_id_;
    std::shared_ptr<bool> alive_ = std::make_shared<bool>(true);
    int closes = 0;
    ~ProtocolDouble() { *alive_ = false; }
    void CloseAudioChannel(bool send_goodbye) {
        assert(!send_goodbye);
        ++closes;
    }
    std::function<void()> ReceiveGoodbye(const std::string& id) {
        struct JsonString { const char* valuestring; } value{id.c_str()};
        auto session_id = &value;
        auto alive = alive_;
        return CALLBACK;
    }
};
int main() {
    ProtocolDouble protocol;
    protocol.session_id_ = "first";
    std::string incoming_json_value = "first";
    auto late_goodbye = protocol.ReceiveGoodbye(incoming_json_value);
    incoming_json_value.assign(1000, 'x');  // The parser's storage is no longer valid.
    protocol.session_id_ = "second";
    late_goodbye();
    assert(protocol.closes == 0);
    auto current_goodbye = protocol.ReceiveGoodbye("second");
    current_goodbye();
    assert(protocol.closes == 1);

    // Preserve the previous compatibility behavior for a present but empty ID.
    protocol.session_id_.clear();
    auto empty_goodbye = protocol.ReceiveGoodbye("");
    empty_goodbye();
    assert(protocol.closes == 2);
    protocol.session_id_ = "third";
    empty_goodbye();
    assert(protocol.closes == 2);

    // A scheduled callback may outlive its Protocol object.
    auto destroyed = std::make_unique<ProtocolDouble>();
    destroyed->session_id_ = "gone";
    auto after_destroy = destroyed->ReceiveGoodbye("gone");
    destroyed.reset();
    after_destroy();
}
'''.replace("CALLBACK", callback)
        with tempfile.TemporaryDirectory(prefix="mqtt-close-test-") as directory:
            source_file = Path(directory) / "test.cc"
            executable = Path(directory) / "test"
            source_file.write_text(harness)
            subprocess.run(
                [compiler, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                 "-fsanitize=address,undefined", str(source_file), "-o", str(executable)],
                check=True, capture_output=True, text=True,
            )
            subprocess.run([str(executable)], check=True, timeout=10)


if __name__ == "__main__":
    unittest.main()
