#include "platform/input.h"

#include "platform/log.h"

const char* action_name(Action a) {
    switch (a) {
        case Action::None: return "none";
        case Action::Quit: return "quit";
        case Action::Menu: return "menu";
        case Action::Back: return "back";
        case Action::PlayPause: return "play/pause";
        case Action::Previous: return "previous";
        case Action::Next: return "next";
        case Action::VolumeUp: return "group volume up";
        case Action::VolumeDown: return "group volume down";
        case Action::PlayerVolumeUp: return "player volume up";
        case Action::PlayerVolumeDown: return "player volume down";
        case Action::ToggleShuffle: return "shuffle";
        case Action::CycleRepeat: return "repeat";
        case Action::SeekBack: return "seek back";
        case Action::SeekForward: return "seek forward";
        case Action::ToggleFullscreen: return "fullscreen";
        case Action::LatencyUp: return "latency +";
        case Action::LatencyDown: return "latency -";
    }
    return "?";
}

Input::~Input() {
    for (auto& [id, pad] : controllers_) SDL_CloseGamepad(pad);
}

void Input::open_all() {
    int count = 0;
    SDL_JoystickID* const ids = SDL_GetJoysticks(&count);
    for (int i = 0; i < count; ++i) open(ids[i]);
    SDL_free(ids);
}

void Input::open(SDL_JoystickID id) {
    if (controllers_.contains(id)) return;  // already open (ADDED event for a startup device)
    if (!SDL_IsGamepad(id)) {
        const char* const name = SDL_GetJoystickNameForID(id);
        logx::info("input: joystick {} ({}) has no gamepad mapping", id, name ? name : "?");
        return;
    }
    SDL_Gamepad* const pad = SDL_OpenGamepad(id);
    if (!pad) {
        logx::warn("input: can't open controller {}: {}", id, SDL_GetError());
        return;
    }
    controllers_[id] = pad;
    const char* const name = SDL_GetGamepadName(pad);
    logx::info("input: opened controller '{}'", name ? name : "?");
}

void Input::close(SDL_JoystickID id) {
    if (const auto it = controllers_.find(id); it != controllers_.end()) {
        SDL_CloseGamepad(it->second);
        controllers_.erase(it);
    }
}

Action Input::handle(const SDL_Event& e) {
    switch (e.type) {
        case SDL_EVENT_QUIT: return Action::Quit;

        case SDL_EVENT_GAMEPAD_ADDED: open(e.gdevice.which); return Action::None;

        case SDL_EVENT_GAMEPAD_REMOVED: close(e.gdevice.which); return Action::None;

        case SDL_EVENT_KEY_DOWN:
            switch (e.key.key) {
                case SDLK_ESCAPE: return Action::Menu;
                case SDLK_BACKSPACE: return Action::Back;
                case SDLK_Q: return Action::Quit;
                case SDLK_SPACE:
                case SDLK_K:
                case SDLK_RETURN: return Action::PlayPause;
                case SDLK_LEFT: return Action::Previous;
                case SDLK_RIGHT: return Action::Next;
                case SDLK_UP: return Action::VolumeUp;
                case SDLK_DOWN: return Action::VolumeDown;
                case SDLK_EQUALS:
                case SDLK_PLUS:
                case SDLK_KP_PLUS: return Action::PlayerVolumeUp;
                case SDLK_MINUS:
                case SDLK_KP_MINUS: return Action::PlayerVolumeDown;
                case SDLK_S: return Action::ToggleShuffle;
                case SDLK_R: return Action::CycleRepeat;
                case SDLK_J: return Action::SeekBack;
                case SDLK_L: return Action::SeekForward;
                case SDLK_F: return Action::ToggleFullscreen;
                case SDLK_RIGHTBRACKET:
                case SDLK_PERIOD: return Action::LatencyUp;
                case SDLK_LEFTBRACKET:
                case SDLK_COMMA: return Action::LatencyDown;
                default: return Action::None;
            }

        case SDL_EVENT_GAMEPAD_BUTTON_DOWN: {
            // The mapping's a/b/x/y are SDL's south/east/west/north; muOS's mapping puts them where the
            // user wants them (its A/B layout setting).
            switch (e.gbutton.button) {
                case SDL_GAMEPAD_BUTTON_SOUTH: return Action::PlayPause;
                case SDL_GAMEPAD_BUTTON_DPAD_LEFT: return Action::Previous;
                case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: return Action::Next;
                case SDL_GAMEPAD_BUTTON_DPAD_UP: return Action::VolumeUp;
                case SDL_GAMEPAD_BUTTON_DPAD_DOWN: return Action::VolumeDown;
                case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: return Action::PlayerVolumeUp;
                case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: return Action::PlayerVolumeDown;
                case SDL_GAMEPAD_BUTTON_WEST: return Action::ToggleShuffle;
                case SDL_GAMEPAD_BUTTON_NORTH: return Action::CycleRepeat;
                case SDL_GAMEPAD_BUTTON_GUIDE: return Action::Menu;  // the Menu button
                case SDL_GAMEPAD_BUTTON_EAST: return Action::Back;
                case SDL_GAMEPAD_BUTTON_BACK: return Action::Menu;  // Select: muOS apps use it for options too
                default: return Action::None;
            }
        }

        case SDL_EVENT_GAMEPAD_AXIS_MOTION: {
            // Triggers report 0..32767; treat > half as pressed, < a quarter as released.
            const auto edge = [&](bool& state, Action a) {
                const int v = e.gaxis.value;
                if (!state && v > 16384) {
                    state = true;
                    return a;
                }
                if (state && v < 8192) state = false;
                return Action::None;
            };
            if (e.gaxis.axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER) return edge(trigger_left_, Action::SeekBack);
            if (e.gaxis.axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) return edge(trigger_right_, Action::SeekForward);
            return Action::None;
        }

        default: return Action::None;
    }
}
