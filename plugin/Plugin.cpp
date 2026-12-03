#include "Broadcaster/Broadcaster.h"
#include "Core/Debug/BedrockLog.h"
#include "falcon/Plugin.hpp"

#include <exception>
#include <filesystem>
#include <memory>
#include <thread>
#include <utility>

namespace {
    class PluginLog final : public ILogEndPoint {
    public:
        void log(const LogDetails &details) override {
            if (details.mLevel >= LogLevel::Error)
                mLogger.error(details.mMessage);
            else if (details.mLevel == LogLevel::Warning)
                mLogger.warning(details.mMessage);
            else
                mLogger.info(details.mMessage);
        }

    private:
        falcon::Logger mLogger;
    };

    class BroadcasterPlugin final : public falcon::Plugin {
    public:
        bool onEnable() override {
            if (!commands().add("broadcaster", "Manages Xbox Live broadcasting",
                                "/broadcaster [status|friends|reload|stop]",
                                [this](falcon::CommandContext &context) { return handleCommand(context); }))
                return false;

            mConfigPath = (std::filesystem::path(dataFolder()) / "broadcaster.json").string();
            startBroadcasting();
            return true;
        }

        void onDisable() override {
            if (mBroadcaster != nullptr)
                mBroadcaster->stop();
            if (mWorker.joinable())
                mWorker.join();
            mBroadcaster.reset();
            if (mLog != nullptr) {
                BedrockLog::shutdown();
                BedrockLog::removeEndPoint(mLog);
                mLog.reset();
            }
        }

    private:
        void startBroadcasting() {
            BroadcasterConfig config;
            bool created = false;
            std::string error;
            if (!BroadcasterConfig::load(mConfigPath, config, created, error, true)) {
                logger().error(error);
                return;
            }
            if (created) {
                logger().info("Created " + mConfigPath + ". Set server.host, then run broadcaster reload.");
                return;
            }
            if (!config.validate(error)) {
                logger().error(error);
                return;
            }

            try {
                mBroadcaster = std::make_unique<Broadcaster>(mConfigPath, std::move(config), true);
                mLog = std::make_shared<PluginLog>();
                BedrockLog::addEndPoint(mLog);
                mWorker = std::thread([this] {
                    try {
                        std::string error;
                        if (!mBroadcaster->run(error))
                            logger().error(error);
                    } catch (const std::exception &error) {
                        logger().error(error.what());
                    } catch (...) {
                        logger().error("Xbox Live broadcasting failed");
                    }
                });
            } catch (const std::exception &error) {
                onDisable();
                logger().error(error.what());
            }
        }

        bool handleCommand(falcon::CommandContext &context) {
            if (context.player().has_value()) {
                context.reply("Run this command from the server console.");
                return true;
            }

            const auto &args = context.arguments();
            const std::string action = args.empty() ? "status" : args.front();
            if (args.size() > 1 || (action != "status" && action != "friends" && action != "reload" && action != "stop"))
                return false;

            if (mBroadcaster == nullptr) {
                if (action == "reload")
                    startBroadcasting();
                else
                    context.reply("Xbox Live broadcasting is inactive.");
                return true;
            }

            if (action == "reload") {
                std::string error;
                context.reply(mBroadcaster->reload(error) ? "Reloaded the broadcasting settings." : error);
            } else if (action == "stop") {
                mBroadcaster->stop();
                context.reply("Stopping Xbox Live broadcasting. Restart the server to broadcast again.");
            } else {
                const auto accounts = mBroadcaster->getStatus();
                if (accounts.empty())
                    context.reply("No broadcasting accounts are active.");
                for (const auto &account: accounts) {
                    if (action == "friends") {
                        const std::string friends = account.mFriendCount < 0 ? "friend list unavailable"
                                : std::to_string(account.mFriendCount) + " / " + std::to_string(mBroadcaster->getMaxFriends());
                        context.reply(account.mName + " " + friends);
                    } else {
                        const std::string state = account.mOnline ? "online" : account.mReason;
                        context.reply(account.mName + " " + account.mGamertag + " " + state + " (" +
                                      std::to_string(account.mTransferred) + " transfers)");
                    }
                }
            }
            return true;
        }

        std::string mConfigPath;
        std::unique_ptr<Broadcaster> mBroadcaster;
        std::shared_ptr<PluginLog> mLog;
        std::thread mWorker;
    };
}

FALCON_PLUGIN(BroadcasterPlugin)
