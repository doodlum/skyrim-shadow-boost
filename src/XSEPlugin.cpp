#include "ShadowBoost.h"


void PatchD3D11();


void MessageHandler(SKSE::MessagingInterface::Message* a_msg)
{
	switch (a_msg->type) {
	case SKSE::MessagingInterface::kPostLoad:
		ShadowBoost::GetSingleton()->g_ENB = reinterpret_cast<ENB_API::ENBSDKALT1001*>(ENB_API::RequestENBAPI(ENB_API::SDKVersion::V1001));
		if (ShadowBoost::GetSingleton()->g_ENB) {
			logger::info("Obtained ENB API");
			ShadowBoost::GetSingleton()->g_ENB->SetCallbackFunction([](ENBCallbackType calltype) {
				switch (calltype) {
				case ENBCallbackType::ENBCallback_PostLoad:
					ShadowBoost::GetSingleton()->LoadINI();
					ShadowBoost::GetSingleton()->RefreshUI();
					break;
				case ENBCallbackType::ENBCallback_PreSave:
					ShadowBoost::GetSingleton()->SaveINI();
					break;
				}
			});
		} else
			logger::info("Unable to acquire ENB API");

		break;

	case SKSE::MessagingInterface::kDataLoaded:
		ShadowBoost::GetSingleton()->Start();
		if (!REL::Module::IsVR() && !GetModuleHandleW(L"Data\\SKSE\\Plugins\\SSEDisplayTweaks.dll")) {
			RE::DebugMessageBox("Warning: ShadowBoost requires SSE Display Tweaks");
		}
		break;
	}
}

void Load()
{
	SKSE::AllocTrampoline(64);
	PatchD3D11();
	ShadowBoost::InstallHooks();
	SKSE::GetMessagingInterface()->RegisterListener(MessageHandler);
}

static void InitializeLog()
{
#ifndef NDEBUG
	auto sink = std::make_shared<spdlog::sinks::msvc_sink_mt>();
#else
	auto path = logger::log_directory();
	if (!path) {
		util::report_and_fail("Failed to find standard logging directory"sv);
	}

	*path /= std::format("{}.log"sv, Plugin::NAME);
	auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(path->string(), true);
#endif

#ifndef NDEBUG
	const auto level = spdlog::level::trace;
#else
	const auto level = spdlog::level::info;
#endif

	auto log = std::make_shared<spdlog::logger>("global log"s, std::move(sink));
	log->set_level(level);
	log->flush_on(level);

	spdlog::set_default_logger(std::move(log));
	spdlog::set_pattern("[%l] %v"s);
}

EXTERN_C [[maybe_unused]] __declspec(dllexport) bool SKSEAPI SKSEPlugin_Load(const SKSE::LoadInterface* a_skse)
{
#ifndef NDEBUG
	while (!IsDebuggerPresent()) {};
#endif
	InitializeLog();
	logger::info("Loaded plugin");
	SKSE::Init(a_skse);
	Load();
	return true;
}

EXTERN_C [[maybe_unused]] __declspec(dllexport) constinit auto SKSEPlugin_Version = []() noexcept {
	SKSE::PluginVersionData v;
	v.PluginName(Plugin::NAME.data());
	v.PluginVersion(Plugin::VERSION);
	v.UsesAddressLibrary();
	v.UsesUpdatedStructs();
	return v;
}();

EXTERN_C [[maybe_unused]] __declspec(dllexport) bool SKSEAPI SKSEPlugin_Query(const SKSE::QueryInterface*, SKSE::PluginInfo* pluginInfo)
{
	pluginInfo->name = SKSEPlugin_Version.pluginName;
	pluginInfo->infoVersion = SKSE::PluginInfo::kVersion;
	pluginInfo->version = SKSEPlugin_Version.pluginVersion;
	return true;
}
