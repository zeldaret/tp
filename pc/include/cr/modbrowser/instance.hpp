#ifndef CR_MODBROWSER_INSTANCE_HPP
#define CR_MODBROWSER_INSTANCE_HPP

#include <functional>
#include <string>

namespace cr::modbrowser {
    using LinkReceiver = std::function<void(const std::string &link)>;

    bool forwardToRunningGame(const std::string &link);

    void enterGameFolder();

    void registerLinkHandler();

    void startLinkListener(LinkReceiver receiver);

    void stopLinkListener();
}

#endif
