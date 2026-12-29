#include "cr/ui/bridge/module.hpp"

#include "cr/ui/setup.hpp"

namespace cr::ui::bridge {
    namespace {
        const char *stepName(setup::Step step) {
            switch (step) {
                case setup::Step::Pick:
                    return "pick";
                case setup::Step::ChooseMode:
                    return "chooseMode";
                case setup::Step::Extracting:
                    return "extracting";
                case setup::Step::Converting:
                    return "converting";
                case setup::Step::Done:
                    return "done";
                case setup::Step::Error:
                    return "error";
                case setup::Step::Finished:
                    return "finished";
                default:
                    return "idle";
            }
        }

        Json errorName(assets::InstallError error) {
            switch (error) {
                case assets::InstallError::NotDisc:
                    return "notDisc";
                case assets::InstallError::WrongDisc:
                    return "wrongDisc";
                case assets::InstallError::WiiDisc:
                    return "wiiDisc";
                case assets::InstallError::Format:
                    return "format";
                case assets::InstallError::Read:
                    return "read";
                case assets::InstallError::Corrupt:
                    return "corrupt";
                case assets::InstallError::Convert:
                    return "convert";
                case assets::InstallError::Busy:
                    return "busy";
                case assets::InstallError::NotGameFolder:
                    return "notGameFolder";
                default:
                    return nullptr;
            }
        }

        Json describe(const setup::State &state) {
            return {
                {"active", state.step != setup::Step::Idle && state.step != setup::Step::Finished},
                {"step", stepName(state.step)},
                {"path", state.path},
                {"isFolder", state.isFolder},
                {"done", state.done},
                {"total", state.total},
                {"error", errorName(state.error)},
            };
        }

        class Setup final : public Module {
        public:
            Setup() {
                answer("setup/state", &Setup::current);
                on("setup/browse", &Setup::browse);
                on("setup/browseFolder", &Setup::browseFolder);
                on("setup/back", &Setup::back);
                on("setup/extract", &Setup::extract);
                on("setup/finish", &Setup::finish);
            }

            void tick(float) override {
                const setup::State state = setup::state();
                if (state.revision == revision_)
                    return;

                revision_ = state.revision;
                Json event = describe(state);
                event["type"] = "setup/changed";
                emit(event);
            }

        private:
            static Json current(const Json &) {
                return describe(setup::state());
            }

            static void browse(const Json &) {
                setup::browse();
            }

            static void browseFolder(const Json &) {
                setup::browseFolder();
            }

            static void back(const Json &) {
                setup::back();
            }

            static void extract(const Json &message) {
                setup::extract(message.value("path", ""), message.value("mode", 0));
            }

            static void finish(const Json &) {
                setup::finish();
            }

            int revision_ = 0;
        };

        CR_BRIDGE_MODULE(Setup)
    } // namespace
} // namespace cr::ui::bridge
