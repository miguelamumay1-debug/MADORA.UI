#pragma once
#include <SDL2/SDL.h>
#include <vector>
#include <string>
#include <cmath>
#include <functional>
#include <algorithm>
#include <cctype>

#ifdef __linux__
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <linux/input.h>
#include <sys/ioctl.h>
#endif

namespace madora {

enum class NavAction {
    None,
    Up,
    Down,
    Left,
    Right,
    A,
    B,
    X,
    Y,
    L1,
    R1,
    L2,
    Start,
    Select,
    VolUp,
    VolDown,
    BrightUp,          // FN+Up or FN+VolUp
    BrightDown,        // FN+Down or FN+VolDown
    PowerTap,          // Short press KEY_POWER (116) -> Sleep / Lockscreen
    FunctionTap,       // FN tap, used twice to unlock
    SearchCombo,       // FN+X or F
    CreateFolderCombo, // FN+Y
    UninstallTrigger,  // Hold FN+R2
    NotificationTap,   // R2 opens the notification center
    ScreenshotCombo,   // FN + R3 captures the current Madora screen
    QuitCombo          // START+SELECT
};

class InputManager {
public:
    bool fnHeld = false;
    bool confirmHeld = false;
    bool r2Held = false;
    bool r3Held = false;
    bool startHeld = false;
    bool selectHeld = false;
    // Press edges stay true for the current poll, even if a quick tap also
    // released before the poll finished draining the input queue.
    bool startPressedThisPoll = false;
    bool selectPressedThisPoll = false;
    bool fnPressedThisPoll = false;
    bool fnReleasedThisPoll = false;
    bool swapAB = false;
    std::function<void()> onStartSelectPress;
    float uninstallHoldProgress = 0.0f; // 0..1 while holding FN+R2
    Uint32 ignorePowerUntilMs_ = 0;

    void resetStartSelectChord() {
        startHeld = false;
        selectHeld = false;
        fnHeld = false;
        startPressedThisPoll = false;
        selectPressedThisPoll = false;
        fnPressedThisPoll = false;
        fnReleasedThisPoll = false;
        fnConsumedByCombo_ = false;
        lastStartDownMs_ = 0;
        lastSelectDownMs_ = 0;
        chordFired_ = false;
    }

    // FN + START terminates the running game session completely.
    bool pollForceCloseTrigger() {
        if (fnHeld && (startHeld || startPressedThisPoll)) {
            fnConsumedByCombo_ = true;
            return true;
        }
        return false;
    }

    // Single FN tap/release (without START) acts as Madora's Home/Suspend button.
    bool pollSuspendTrigger() {
        if (fnPressedThisPoll && !startHeld) {
            fnConsumedByCombo_ = false;
        }
        if (fnReleasedThisPoll) {
            bool shouldSuspend = !fnConsumedByCombo_ && !startHeld;
            fnConsumedByCombo_ = false;
            return shouldSuspend;
        }
        return false;
    }

    // Detects START + SELECT as a combination with a brief window (220 ms)
    // without triggering on a single START or SELECT press.
    bool pollStartSelectChord(Uint32 windowMs = 220) {
        const Uint32 now = SDL_GetTicks();
        if (startPressedThisPoll) lastStartDownMs_ = now;
        if (selectPressedThisPoll) lastSelectDownMs_ = now;

        if (!startHeld && !selectHeld && !startPressedThisPoll && !selectPressedThisPoll) {
            chordFired_ = false;
            return false;
        }
        if (chordFired_) return false;

        const bool simultaneous = startHeld && selectHeld;
        const bool startMatchedRecentSelect = startPressedThisPoll &&
            (selectHeld || (lastSelectDownMs_ != 0 && static_cast<Uint32>(now - lastSelectDownMs_) <= windowMs));
        const bool selectMatchedRecentStart = selectPressedThisPoll &&
            (startHeld || (lastStartDownMs_ != 0 && static_cast<Uint32>(now - lastStartDownMs_) <= windowMs));

        if (simultaneous || startMatchedRecentSelect || selectMatchedRecentStart) {
            chordFired_ = true;
            lastStartDownMs_ = 0;
            lastSelectDownMs_ = 0;
            return true;
        }
        return false;
    }

    void init() {
#ifdef __linux__
        openAllEvdev();
        if (evdevs_.empty()) {
            for (int i = 0; i < SDL_NumJoysticks(); ++i) {
                if (SDL_IsGameController(i)) controllers_.push_back(SDL_GameControllerOpen(i));
                else joysticks_.push_back(SDL_JoystickOpen(i));
            }
        }
#else
        for (int i = 0; i < SDL_NumJoysticks(); ++i) {
            if (SDL_IsGameController(i)) controllers_.push_back(SDL_GameControllerOpen(i));
            else joysticks_.push_back(SDL_JoystickOpen(i));
        }
#endif
    }

    void shutdown() {
#ifdef __linux__
        for (auto& d : evdevs_) {
            if (d.fd >= 0) {
                if (d.grabbed) ioctl(d.fd, EVIOCGRAB, 0);
                close(d.fd);
            }
        }
        evdevs_.clear();
#endif
        for (auto* c : controllers_) if (c) SDL_GameControllerClose(c);
        for (auto* j : joysticks_) if (j) SDL_JoystickClose(j);
        controllers_.clear();
        joysticks_.clear();
    }

    void suppressPowerKeyFor(Uint32 durationMs) {
        ignorePowerUntilMs_ = SDL_GetTicks() + durationMs;
    }

    void poll(float dt, std::vector<NavAction>& outActions, bool& outQuit) {
        outActions.clear();
        outQuit = false;
        startPressedThisPoll = false;
        selectPressedThisPoll = false;
        fnPressedThisPoll = false;
        fnReleasedThisPoll = false;

        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) {
                outQuit = true;
                return;
            }
            if (e.type == SDL_KEYDOWN && !e.key.repeat) {
                if ((e.key.keysym.sym == SDLK_SPACE || e.key.keysym.sym == SDLK_BACKSPACE) && onStartSelectPress)
                    onStartSelectPress();
                if (e.key.keysym.sym == SDLK_SPACE) { startHeld = true; startPressedThisPoll = true; }
                if (e.key.keysym.sym == SDLK_BACKSPACE) { selectHeld = true; selectPressedThisPoll = true; }
                NavAction a = mapKeyboard(e.key.keysym.sym);
                if (a == NavAction::A) confirmHeld = true;
                if (a != NavAction::None) outActions.push_back(a);
            } else if (e.type == SDL_KEYUP) {
                if (e.key.keysym.sym == SDLK_SPACE) startHeld = false;
                if (e.key.keysym.sym == SDLK_BACKSPACE) selectHeld = false;
                if (mapKeyboard(e.key.keysym.sym) == NavAction::A) confirmHeld = false;
            }
            if (e.type == SDL_CONTROLLERBUTTONDOWN) {
                if ((e.cbutton.button == SDL_CONTROLLER_BUTTON_START || e.cbutton.button == SDL_CONTROLLER_BUTTON_BACK) && onStartSelectPress)
                    onStartSelectPress();
                if (e.cbutton.button == SDL_CONTROLLER_BUTTON_START) { startHeld = true; startPressedThisPoll = true; }
                if (e.cbutton.button == SDL_CONTROLLER_BUTTON_BACK) { selectHeld = true; selectPressedThisPoll = true; }
                if (e.cbutton.button == SDL_CONTROLLER_BUTTON_RIGHTSTICK) {
                    r3Held = true;
                    if (fnHeld) outActions.push_back(NavAction::ScreenshotCombo);
                }
                if (
#ifdef __linux__
                    evdevs_.empty()
#else
                    true
#endif
                ) {
                    NavAction a = mapControllerBtn(e.cbutton.button);
                    if (a == NavAction::A) confirmHeld = true;
                    if (a != NavAction::None) outActions.push_back(a);
                }
            } else if (e.type == SDL_CONTROLLERBUTTONUP) {
                if (e.cbutton.button == SDL_CONTROLLER_BUTTON_START) startHeld = false;
                if (e.cbutton.button == SDL_CONTROLLER_BUTTON_BACK) selectHeld = false;
                if (e.cbutton.button == SDL_CONTROLLER_BUTTON_RIGHTSTICK) r3Held = false;
                if (mapControllerBtn(e.cbutton.button) == NavAction::A) confirmHeld = false;
            } else if (e.type == SDL_JOYHATMOTION) {
                if (
#ifdef __linux__
                    evdevs_.empty()
#else
                    true
#endif
                ) {
                    if (e.jhat.value & SDL_HAT_UP) outActions.push_back(NavAction::Up);
                    if (e.jhat.value & SDL_HAT_DOWN) outActions.push_back(NavAction::Down);
                    if (e.jhat.value & SDL_HAT_LEFT) outActions.push_back(NavAction::Left);
                    if (e.jhat.value & SDL_HAT_RIGHT) outActions.push_back(NavAction::Right);
                }
            }
        }

#ifdef __linux__
        pollEvdev(outActions);
#endif

        // Hold FN + R2 for 1.2s to uninstall selected game
        if (fnHeld && r2Held) {
            uninstallHoldProgress += dt / 1.2f;
            if (uninstallHoldProgress >= 1.0f) {
                uninstallHoldProgress = 0.0f;
                r2Held = false;
                outActions.push_back(NavAction::UninstallTrigger);
            }
        } else {
            uninstallHoldProgress = 0.0f;
        }

        // Smooth directional hold-to-repeat at 60 FPS
        for (int i = 0; i < 4; ++i) {
            if (dirHeld_[i]) {
                dirTimer_[i] += dt;
                float threshold = dirFirstRepeat_[i] ? 0.30f : 0.11f;
                if (dirTimer_[i] >= threshold) {
                    dirTimer_[i] = 0.0f;
                    dirFirstRepeat_[i] = false;
                    outActions.push_back(static_cast<NavAction>(static_cast<int>(NavAction::Up) + i));
                }
            }
        }
    }

private:
    Uint32 lastStartDownMs_ = 0;
    Uint32 lastSelectDownMs_ = 0;
    bool chordFired_ = false;
    bool fnConsumedByCombo_ = false;
    bool dirHeld_[4] = {false, false, false, false}; // Up, Down, Left, Right
    float dirTimer_[4] = {0, 0, 0, 0};
    bool dirFirstRepeat_[4] = {true, true, true, true};

    void setDirHeld(int dirIdx, bool pressed, std::vector<NavAction>& out) {
        if (pressed && !dirHeld_[dirIdx]) {
            dirHeld_[dirIdx] = true;
            dirTimer_[dirIdx] = 0.0f;
            dirFirstRepeat_[dirIdx] = true;
            out.push_back(static_cast<NavAction>(static_cast<int>(NavAction::Up) + dirIdx));
        } else if (!pressed) {
            dirHeld_[dirIdx] = false;
        }
    }

    NavAction applyAB(NavAction raw) const {
        if (!swapAB) return raw;
        if (raw == NavAction::A) return NavAction::B;
        if (raw == NavAction::B) return NavAction::A;
        return raw;
    }

    NavAction mapKeyboard(SDL_Keycode sym) {
        switch (sym) {
            case SDLK_UP:     return NavAction::Up;
            case SDLK_DOWN:   return NavAction::Down;
            case SDLK_LEFT:   return NavAction::Left;
            case SDLK_RIGHT:  return NavAction::Right;
            case SDLK_RETURN:
            case SDLK_z:      return applyAB(NavAction::A);
            case SDLK_ESCAPE:
            case SDLK_x:      return applyAB(NavAction::B);
            case SDLK_a:      return NavAction::Y;
            case SDLK_s:      return NavAction::X;
            case SDLK_q:      return NavAction::L1;
            case SDLK_TAB:
            case SDLK_e:      return NavAction::R1;
            case SDLK_f:      return NavAction::SearchCombo;
            case SDLK_SPACE:  return NavAction::Start;
            case SDLK_EQUALS: return NavAction::VolUp;
            case SDLK_MINUS:  return NavAction::VolDown;
            default:          return NavAction::None;
        }
    }

#ifdef __linux__
    struct EvdevDevice {
        int fd = -1;
        bool powerOnly = false;
        bool grabbed = false;
        int minX = -32768, maxX = 32767;
        int minY = -32768, maxY = 32767;
        bool hasAbsX = false;
        bool hasAbsY = false;
    };
    std::vector<EvdevDevice> evdevs_;

    void openAllEvdev() {
        std::vector<std::string> paths;
        DIR* inputDir = opendir("/dev/input");
        if (inputDir) {
            while (dirent* entry = readdir(inputDir)) {
                const std::string name = entry->d_name;
                if (name.rfind("event", 0) != 0 || name.size() <= 5) continue;
                if (!std::all_of(name.begin() + 5, name.end(), [](unsigned char c) { return std::isdigit(c); })) continue;
                paths.push_back(std::string("/dev/input/") + name);
            }
            closedir(inputDir);
        }
        std::sort(paths.begin(), paths.end());

        for (const auto& path : paths) {
            int fd = open(path.c_str(), O_RDONLY | O_NONBLOCK);
            if (fd < 0) continue;

            // Ignore power keys, audio devices and other event nodes. Treating
            // any openable evdev as a gamepad used to disable SDL fallback.
            constexpr size_t wordBits = sizeof(unsigned long) * 8;
            std::vector<unsigned long> eventBits((EV_MAX + wordBits) / wordBits, 0);
            std::vector<unsigned long> keyBits((KEY_MAX + wordBits) / wordBits, 0);
            if (ioctl(fd, EVIOCGBIT(0, eventBits.size() * sizeof(unsigned long)), eventBits.data()) < 0 ||
                !(eventBits[EV_KEY / wordBits] & (1UL << (EV_KEY % wordBits))) ||
                ioctl(fd, EVIOCGBIT(EV_KEY, keyBits.size() * sizeof(unsigned long)), keyBits.data()) < 0) {
                close(fd);
                continue;
            }
            const int padKeys[] = {KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_SELECT,
                                   BTN_A, BTN_B, BTN_X, BTN_Y, BTN_TL, BTN_TR,
                                   BTN_TR2, BTN_SELECT, BTN_START, 704, 705, 708};
            bool isPad = false;
            for (int code : padKeys) {
                if (code >= 0 && code <= KEY_MAX && (keyBits[code / wordBits] & (1UL << (code % wordBits)))) {
                    isPad = true;
                    break;
                }
            }
            const bool hasPowerKey = KEY_POWER <= KEY_MAX &&
                (keyBits[KEY_POWER / wordBits] & (1UL << (KEY_POWER % wordBits)));
            if (!isPad && !hasPowerKey) {
                close(fd);
                continue;
            }

            EvdevDevice dev;
            dev.fd = fd;
            if (hasPowerKey) {
                // Keep logind from handling the same power press in parallel.
                // Madora polls this fd directly, including when it is also a pad.
                if (ioctl(fd, EVIOCGRAB, 1) == 0) dev.grabbed = true;
                else if (!isPad) { close(fd); continue; }
                dev.powerOnly = !isPad;
            }
            struct input_absinfo absX{}, absY{};
            if (ioctl(fd, EVIOCGABS(ABS_X), &absX) == 0 && absX.maximum > absX.minimum) {
                dev.hasAbsX = true;
                dev.minX = absX.minimum;
                dev.maxX = absX.maximum;
            }
            if (ioctl(fd, EVIOCGABS(ABS_Y), &absY) == 0 && absY.maximum > absY.minimum) {
                dev.hasAbsY = true;
                dev.minY = absY.minimum;
                dev.maxY = absY.maximum;
            }
            evdevs_.push_back(dev);
        }
    }

    void pollEvdev(std::vector<NavAction>& out) {
        struct input_event ev{};
        for (auto& d : evdevs_) {
            while (read(d.fd, &ev, sizeof(ev)) == sizeof(ev)) {
                if (ev.type == EV_KEY) {
                    bool down = (ev.value == 1);
                    bool up   = (ev.value == 0);
                    if (!down && !up) continue;

                    if (d.powerOnly) {
                        if (ev.code == KEY_POWER && down && SDL_TICKS_PASSED(SDL_GetTicks(), ignorePowerUntilMs_))
                            out.push_back(NavAction::PowerTap);
                        continue;
                    }

                    // Exact codes from rk3326-rg351mp-linux.dtb (odroidgo3-joypad / GO-Super Gamepad)
                    switch (ev.code) {
                        case 544: // 0x220 HGPIO DPAD-UP
                        case KEY_UP:
                            if (fnHeld) { if (down) out.push_back(NavAction::BrightUp); }
                            else setDirHeld(0, down, out);
                            break;
                        case 545: // 0x221 HGPIO DPAD-DOWN
                        case KEY_DOWN:
                            if (fnHeld) { if (down) out.push_back(NavAction::BrightDown); }
                            else setDirHeld(1, down, out);
                            break;
                        case 546: // 0x222 HGPIO DPAD-LEFT
                        case KEY_LEFT:
                            setDirHeld(2, down, out); break;
                        case 547: // 0x223 HGPIO DPAD-RIGHT
                        case KEY_RIGHT:
                            setDirHeld(3, down, out); break;

                        case 305: // 0x131 HGPIO BTN-A (BTN_EAST)
                            confirmHeld = down;
                            if (down) out.push_back(applyAB(NavAction::A));
                            break;
                        case 304: // 0x130 HGPIO BTN-B (BTN_SOUTH)
                            if (down) out.push_back(applyAB(NavAction::B));
                            break;
                        case 307: // 0x133 HGPIO BTN-X (BTN_NORTH)
                            if (down) out.push_back(fnHeld ? NavAction::SearchCombo : NavAction::X);
                            break;
                        case 308: // 0x134 HGPIO BTN-Y (BTN_WEST)
                            if (down) out.push_back(fnHeld ? NavAction::CreateFolderCombo : NavAction::Y);
                            break;

                        case 310: // 0x136 HGPIO BTN_TL (L1)
                            if (down) out.push_back(NavAction::L1);
                            break;
                        case 311: // 0x137 HGPIO BTN_TR (R1)
                            if (down) out.push_back(NavAction::R1);
                            break;
                        case 312: // 0x138 HGPIO BTN_TL2 (L2)
                            if (down) out.push_back(NavAction::L2);
                            break;
                        case 313: // 0x139 HGPIO BTN_TR2 (R2)
                            r2Held = down;
                            if (down && !fnHeld) out.push_back(NavAction::NotificationTap);
                            break;
                        case 318: // BTN_THUMBR / R3
                            r3Held = down;
                            if (down && fnHeld) out.push_back(NavAction::ScreenshotCombo);
                            break;

                        case 704: // 0x2C0 HBTN_SELECT
                        case 314: // BTN_SELECT
                        case KEY_SELECT:
                            if (down && onStartSelectPress) onStartSelectPress();
                            selectHeld = down;
                            if (down) {
                                selectPressedThisPoll = true;
                                if (startHeld) out.push_back(NavAction::QuitCombo);
                                else out.push_back(NavAction::Select);
                            }
                            break;
                        case 705: // 0x2C1 HBTN_START
                        case 315: // BTN_START
                            if (down && onStartSelectPress) onStartSelectPress();
                            startHeld = down;
                            if (down) {
                                startPressedThisPoll = true;
                                if (selectHeld) out.push_back(NavAction::QuitCombo);
                                else out.push_back(NavAction::Start);
                            }
                            break;
                        case 708: // 0x2C4 HGPIO BTN_F (FN)
                            fnHeld = down;
                            if (down) {
                                fnPressedThisPoll = true;
                                if (!startHeld) fnConsumedByCombo_ = false;
                                out.push_back(NavAction::FunctionTap);
                            } else if (up) {
                                fnReleasedThisPoll = true;
                            }
                            break;
                        case 115: // KEY_VOLUMEUP (rg351-keys)
                            if (down) out.push_back(fnHeld ? NavAction::BrightUp : NavAction::VolUp);
                            break;
                        case 114: // KEY_VOLUMEDOWN (rg351-keys)
                            if (down) out.push_back(fnHeld ? NavAction::BrightDown : NavAction::VolDown);
                            break;
                        case 116: // KEY_POWER (pwrkey in rk3326 DTB)
                            if (down && SDL_TICKS_PASSED(SDL_GetTicks(), ignorePowerUntilMs_)) out.push_back(NavAction::PowerTap);
                            break;
                        default: break;
                    }
                } else if (ev.type == EV_ABS) {
                    if (ev.code == ABS_HAT0X) {
                        setDirHeld(2, ev.value < 0, out);
                        setDirHeld(3, ev.value > 0, out);
                    } else if (ev.code == ABS_HAT0Y) {
                        setDirHeld(0, ev.value < 0, out);
                        setDirHeld(1, ev.value > 0, out);
                    } else if (ev.code == ABS_X && d.hasAbsX) {
                        int center = (d.minX + d.maxX) / 2;
                        int dead   = (d.maxX - d.minX) / 4;
                        setDirHeld(2, ev.value < center - dead, out);
                        setDirHeld(3, ev.value > center + dead, out);
                    } else if (ev.code == ABS_Y && d.hasAbsY) {
                        int center = (d.minY + d.maxY) / 2;
                        int dead   = (d.maxY - d.minY) / 4;
                        setDirHeld(0, ev.value < center - dead, out);
                        setDirHeld(1, ev.value > center + dead, out);
                    }
                }
            }
        }
    }
#endif
    std::vector<SDL_GameController*> controllers_;
    std::vector<SDL_Joystick*> joysticks_;

    NavAction mapControllerBtn(Uint8 btn) {
        switch (btn) {
            case SDL_CONTROLLER_BUTTON_DPAD_UP:    return NavAction::Up;
            case SDL_CONTROLLER_BUTTON_DPAD_DOWN:  return NavAction::Down;
            case SDL_CONTROLLER_BUTTON_DPAD_LEFT:  return NavAction::Left;
            case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: return NavAction::Right;
            case SDL_CONTROLLER_BUTTON_A:          return applyAB(NavAction::A);
            case SDL_CONTROLLER_BUTTON_B:          return applyAB(NavAction::B);
            case SDL_CONTROLLER_BUTTON_X:          return NavAction::X;
            case SDL_CONTROLLER_BUTTON_Y:          return NavAction::Y;
            case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:  return NavAction::L1;
            case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return NavAction::R1;
            case SDL_CONTROLLER_BUTTON_START:      return NavAction::Start;
            case SDL_CONTROLLER_BUTTON_BACK:       return NavAction::Select;
            default: return NavAction::None;
        }
    }
};

} // namespace madora
