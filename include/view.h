#pragma once

#include <memory>

#include "settings.h"
#include "ui_channel.h"

class IView
{
public:
	virtual ~IView() = default;

	virtual void show_minimized() = 0;
	virtual void close() = 0;
	virtual void start_window_drag() = 0;
	virtual void on_update_requested(Action handler) = 0;
};
using IViewPtr = std::unique_ptr<IView>;

IViewPtr create_view(SettingsPtr settings, IUiChannelPtr ui_channel);
