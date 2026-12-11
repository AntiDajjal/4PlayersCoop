#include "../story_probe.cpp"

bool test_input_page();

namespace {
std::uint64_t hash;
std::vector<std::uint64_t> args;
std::uint64_t result[2];
std::uint64_t occupants[4];
int cameraReleases = 0;
int passengers = 3;
int unavailableSeat = -2;

struct RemovalMock {
    Ref actor{31, 41};
    Ref protagonist{31, 99};
    Ref persistent{61, 71};
    Ref persistentActor{};
    bool exists = true;
    bool hasContextNative = true;
    bool validContext = true;
    bool alreadyOwned = false;
    bool claimed = false;
    bool refusesRemoval = false;
    int deleteCalls = 0;
    int despawnCalls = 0;
};
RemovalMock* removalMock = nullptr;

int native_exists(std::uint64_t name) {
    return removalMock && removalMock->hasContextNative &&
        name == shvi_engine_hash("VI_COOP_REQUEST_PED_REMOVAL_CONTEXT");
}

std::vector<Ref> skinCandidates;

int list_mock_peds(std::uint32_t kind, Ref* out, int max) {
    if (kind != SHVI_ENTITY_PED) std::abort();
    if (!out) return static_cast<int>(skinCandidates.size());
    const int count = std::min(max, static_cast<int>(skinCandidates.size()));
    std::copy_n(skinCandidates.begin(), count, out);
    return count;
}

void native_init(std::uint64_t next) {
    hash = next;
    args.clear();
}
void native_push(std::uint64_t argument) {
    args.push_back(argument);
}
std::uint64_t* native_call() {
    result[0] = result[1] = 0;
    if (hash == kPublishCoopView && args.size() == 2 && args[0] == 0 && args[1] == 0) {
        ++cameraReleases;
    } else if (hash == shvi_engine_hash("DOES_ENTITY_EXIST")) {
        const Ref ref{args.at(0), args.at(1)};
        result[0] = valid(ref) && (!removalMock || !same(ref, removalMock->actor) || removalMock->exists);
    } else if (removalMock && hash == shvi_engine_hash("PLAYER_PED_ID")) {
        result[0] = removalMock->protagonist.lo;
        result[1] = removalMock->protagonist.hi;
    } else if (removalMock && hash == shvi_engine_hash("VI_COOP_REQUEST_PED_REMOVAL_CONTEXT")) {
        result[0] = removalMock->validContext;
    } else if (removalMock && hash == shvi_engine_hash("SET_ENTITY_AS_MISSION_ENTITY")) {
        if (!removalMock->validContext || !same({args.at(0), args.at(1)}, removalMock->actor) ||
            !args.at(2) || !args.at(3)) std::abort();
        removalMock->claimed = true;
    } else if (removalMock && hash == shvi_engine_hash("DELETE_PED")) {
        auto* ref = reinterpret_cast<Ref*>(args.at(0));
        if (!same(*ref, removalMock->actor)) std::abort();
        ++removalMock->deleteCalls;
        if ((removalMock->alreadyOwned || removalMock->claimed) && !removalMock->refusesRemoval) {
            removalMock->exists = false;
        }
        *ref = {};
    } else if (removalMock && hash == shvi_engine_hash("_GET_PERSCHAR_PED_INDEX")) {
        if (!same({args.at(0), args.at(1)}, removalMock->persistent)) std::abort();
        result[0] = removalMock->persistentActor.lo;
        result[1] = removalMock->persistentActor.hi;
    } else if (removalMock && hash == shvi_engine_hash("_FORCE_DESPAWN_PERSCHAR")) {
        if (!same({args.at(0), args.at(1)}, removalMock->persistent)) std::abort();
        ++removalMock->despawnCalls;
        if (!removalMock->refusesRemoval) removalMock->exists = false;
    } else if (hash == shvi_engine_hash("GET_ENTITY_COORDS")) {
        const Vec3 position{static_cast<float>(args.at(1)), 0, 0};
        std::memcpy(result, &position, sizeof(position));
    }
    else if (hash == shvi_engine_hash("GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS")) result[0] = passengers;
    else if (hash == shvi_engine_hash("GET_PED_IN_VEHICLE_SEAT")) {
        result[0] = occupants[static_cast<int>(args.at(2)) + 1];
    } else if (hash == shvi_engine_hash("IS_VEHICLE_SEAT_FREE")) {
        const int seat = static_cast<int>(args.at(2));
        result[0] = !occupants[seat + 1] && seat != unavailableSeat;
    } else {
        std::abort();
    }
    return result;
}

void expect(bool condition, const char* failure) {
    if (condition) return;
    std::fprintf(stderr, "%s\n", failure);
    std::exit(1);
}

void test_protagonist_input() {
    using coop_input::Route;
    expect(protagonist_route(InputDevice::Pad0, true, true, false) == Route::Legacy,
           "Solo automatic play must leave keyboard and controller routing to the host.");
    for (const int key : std::array<int, 4>{shvi::ui::vk::Return, kVkEscape, shvi::ui::vk::Left, kVkW}) {
        expect(keyboard_gameplay_active([key](int vk) { return vk == key; }),
               "Game menu and movement keys must be able to take over from an idle controller.");
    }
    expect(!keyboard_gameplay_active([](int vk) { return vk == kVkCtrl || vk == kVkW; }),
           "Co-op shortcuts must not switch the protagonist to the keyboard.");
    const auto controller = protagonist_route(InputDevice::Pad1, false, true, false);
    expect(controller != Route::Keyboard && controller != Route::Muted && controller != Route::Legacy,
           "Explicit controller selection must still route to the selected controller.");
    expect(protagonist_route(InputDevice::Pad1, false, true, true) == Route::Keyboard,
           "An unused keyboard must be available even with a controller assigned to the protagonist.");
    expect(protagonist_route(InputDevice::Pad1, false, false, true) == controller &&
           protagonist_route(InputDevice::Keyboard, false, false, true) == Route::Muted,
           "An active clone's keyboard must never also feed the protagonist.");
    expect(protagonist_route(InputDevice::Pad1, false, true, true) == Route::Keyboard,
           "The protagonist must regain keyboard input when the keyboard clone is gone.");
}

void test_clone_removal() {
    RemovalMock engine;
    removalMock = &engine;
    CloneSlot clone{};
    clone.actor = engine.actor;
    engine.validContext = false;
    expect(!try_remove_clone(clone, engine.protagonist, true, true) && engine.exists &&
           engine.deleteCalls == 0 && !engine.claimed,
           "A tick without a script mission context must defer removal before calling the engine.");
    engine.hasContextNative = false;
    expect(!try_remove_clone(clone, engine.protagonist, true, true) && engine.exists &&
           engine.deleteCalls == 1 && !engine.claimed,
           "A core without the context check must never attempt mission ownership transfer.");
    engine.hasContextNative = true;
    engine.validContext = true;
    engine.alreadyOwned = true;
    expect(try_remove_clone(clone, engine.protagonist, true, true) &&
           !engine.exists && engine.deleteCalls == 2 && !engine.claimed,
           "The original owning context should delete the ped without a transfer.");
    engine.exists = true;
    engine.alreadyOwned = false;
    expect(!try_remove_clone(clone, engine.protagonist, false, true) && engine.exists,
           "The simulated engine must refuse to delete an unclaimed ped.");
    engine.refusesRemoval = true;
    expect(!try_remove_clone(clone, engine.protagonist, true, true) && same(clone.actor, engine.actor),
           "A rejected deletion must preserve the full actor reference for the next attempt.");
    engine.refusesRemoval = false;
    expect(try_remove_clone(clone, engine.protagonist, true, true) && !engine.exists,
           "Claim the ped before deletion and confirm it disappeared.");
    const int previousDeletes = engine.deleteCalls;
    expect(try_remove_clone(clone, engine.protagonist, true, true) && engine.deleteCalls == previousDeletes,
           "An already-gone clone must complete without another deletion.");

    // Exercise the removal path with movement, vehicle, combat and downed state.
    for (bool CloneSlot::*state : {&CloneSlot::wasMoving, &CloneSlot::wasInVeh,
                                  &CloneSlot::wasAiming, &CloneSlot::isDowned, &CloneSlot::usesNpcAppearance}) {
        ++engine.actor.hi;
        clone = {};
        clone.actor = engine.actor;
        clone.*state = true;
        engine.exists = true;
        engine.claimed = false;
        expect(try_remove_clone(clone, engine.protagonist, true, true) && !engine.exists,
               "A newly spawned clone in any tracked state must still be deleted.");
    }

    engine.exists = true;
    const int deleteCalls = engine.deleteCalls;
    clone.actor = engine.protagonist;
    expect(!try_remove_clone(clone, engine.actor, true, true) && engine.deleteCalls == deleteCalls,
           "A stale clone slot must never delete the current protagonist.");
    clone.actor = engine.actor;
    clone.persChar = engine.persistent;
    engine.persistentActor = engine.protagonist;
    expect(!try_remove_clone(clone, engine.protagonist, true, true) && engine.despawnCalls == 0,
           "A persistent character that now refers to another actor must be left alone.");
    engine.persistentActor = engine.actor;
    engine.refusesRemoval = true;
    expect(!try_remove_clone(clone, engine.protagonist, true, true) && engine.despawnCalls == 1,
           "Sending a persistent despawn request must not count as completed while the actor exists.");
    engine.refusesRemoval = false;
    expect(try_remove_clone(clone, engine.protagonist, true, true) && !engine.exists &&
           engine.despawnCalls == 2 && engine.deleteCalls == deleteCalls,
           "A persistent actor must be removed through its own despawn native.");
    removalMock = nullptr;
}
}

int main() {
    expect(test_input_page(), "The plugin must use a supported, coherent host input page and update its route.");
    test_protagonist_input();
    const auto pad = host_gamepad({0x0000800100ff1020, 0x7fff0000});
    expect(pad.wButtons == (kXInputLeftThumb | kXInputY) &&
        pad.bLeftTrigger == 255 && pad.sThumbLX == -32767 && pad.sThumbRY == 32767,
        "The plugin must decode the host's normalized controller frame.");
    for (std::size_t slot = 0; slot < kControllerSlots.size(); ++slot) {
        expect(input_preference_device(input_preference_value(kControllerSlots[slot], false)) == kControllerSlots[slot],
            "Saved controller numbers must round-trip in physical host order.");
    }
    expect(input_preference_value(InputDevice::None, true) != input_preference_value(InputDevice::None, false),
        "Automatic and unassigned must remain distinct in the profile.");
    const auto borrow = coop_menu::Menu::AppearancePrompt(1, "Aim at an NPC");
    expect(borrow[1].text == "Borrow appearance for Clone 2", "Confirmation must name the receiving clone.");
    shvi_api api{};
    api.size = sizeof(api);
    api.log = [](const char*) {};
    api.native_init = native_init;
    api.native_push64 = native_push;
    api.native_call = native_call;
    api.native_exists = native_exists;
    api.world_get_all = list_mock_peds;
    shvi::api() = &api;
    test_clone_removal();
    skinCandidates.resize(257, Ref{11, 30});
    skinCandidates.push_back({11, 1});
    skinCandidates.push_back({11, 3});
    const Ref exact = find_nearest_skin_source(Vec3{0, 0, 0}, 25, [](Ref candidate) {
        return candidate.hi != 1;
    });
    expect(same(exact, Ref{11, 3}), "Skin selection must preserve both halves of the eligible NPC reference.");
    expect(!valid(find_nearest_skin_source(Vec3{0, 0, 0}, 2, [](Ref candidate) {
        return candidate.hi != 1;
    })), "Skin selection must not substitute an NPC outside the requested radius.");
    const Ref car{1, 0}, actor{2, 0}, teammate{3, 0};
    std::vector<CloneSlot> clones;
    expect(choose_vehicle_seat(car, true, {}, clones, actor, 100) == -1, "Empty vehicle should allow a driver.");
    occupants[0] = 4;
    expect(choose_vehicle_seat(car, true, {}, clones, actor, 100) == 0, "NPC driver should stay in place.");
    occupants[0] = teammate.lo;
    occupants[1] = 9;
    expect(choose_vehicle_seat(car, true, {}, clones, actor, 100) == 1, "Skip an occupied passenger seat.");
    expect(free_passenger_seat(car, true, {car, 1}, clones, actor, 100) == 2, "Honor protagonist's seat reservation.");
    occupants[2] = occupants[3] = 9;
    expect(!choose_vehicle_seat(car, true, {}, clones, actor, 100), "Reject a full vehicle.");
    occupants[0] = occupants[1] = occupants[2] = occupants[3] = 0;
    expect(choose_vehicle_seat(car, true, {car, -1}, clones, actor, 100) == 0, "Honor incoming protagonist.");
    CloneSlot clone{};
    clone.actor = teammate;
    clone.targetVeh = car;
    clone.targetSeat = -1;
    clone.targetVehUntilMs = 200;
    clones.push_back(clone);
    expect(choose_vehicle_seat(car, true, {}, clones, actor, 100) == 0, "Honor incoming clone.");
    expect(choose_vehicle_seat(car, true, {}, clones, actor, 200) == -1, "Expire a clone's reservation.");
    unavailableSeat = -1;
    expect(choose_vehicle_seat(car, true, {}, clones, actor, 200) == 0, "Respect the engine's free-seat result.");
    passengers = 0;
    expect(!choose_vehicle_seat(car, true, {}, clones, actor, 200), "Reject a vehicle without a passenger seat.");
    std::vector<CloneSlot> sparseClones(2);
    sparseClones[0].slotId = 2;
    sparseClones[1].slotId = 0;
    expect(find_active_clone(sparseClones, 1) == sparseClones.end(), "A vacant slot must not refer to another clone.");
    expect(next_demo_target(0, sparseClones) == 1 && next_demo_target(1, sparseClones) == 3 &&
           next_demo_target(3, sparseClones) == 0, "Controller transfer must skip empty slots.");
    expect(demo_device(0, 1, InputDevice::Joy0, sparseClones) == InputDevice::Joy0,
           "The main controller must use the selected slot.");
    expect(demo_device(2, 1, InputDevice::Joy0, sparseClones) == InputDevice::Keyboard,
           "The keyboard must go to the next active slot.");
    XInputState pads[4]{};
    const bool connected[4]{true, true, false, false};
    WinMmPadInfo joy[4]{};
    bool prevJump[static_cast<int>(InputDevice::Count)]{}, prevVeh[static_cast<int>(InputDevice::Count)]{},
         prevWeapon[static_cast<int>(InputDevice::Count)]{};
    pads[1].Gamepad.sThumbLY = 32767;
    pads[1].Gamepad.wButtons = kXInputA;
    auto input = read_device_input(InputDevice::Pad1, pads, connected, joy, prevJump, prevVeh, prevWeapon);
    expect(input.moveFwd > 0.99f && input.sprint && !input.jumpPressed, "A sprints while analog movement remains active.");
    pads[1].Gamepad.wButtons = kXInputX | kXInputY;
    input = read_device_input(InputDevice::Pad1, pads, connected, joy, prevJump, prevVeh, prevWeapon);
    expect(input.jumpPressed && input.vehTogglePressed, "X jumps and Y enters on the press.");
    input = read_device_input(InputDevice::Pad1, pads, connected, joy, prevJump, prevVeh, prevWeapon);
    expect(!input.jumpPressed && !input.vehTogglePressed, "Held input must not repeat.");
    CoopCamera camera{};
    camera.enable({Vec3{1, 2, 3}, Vec3{2, 3, 3}}, Vec3{1, -5, 7}, 56, true, Vec3{0, 0, 1.25f});
    camera.active = false;
    camera.renderConfirmed = true;
    camera.timeWithoutViewport = 3.0f;
    camera.resume();
    expect(camera.active && camera.hasPose && !camera.renderConfirmed && camera.timeWithoutViewport == 0,
           "A resumed camera must retry its viewport.");
    expect(std::fabs(camera.yawRad - 1.25f) < 0.001f, "A resumed camera must retain its orbit.");

    CoopCamera sessionCamera{};
    sessionCamera.update_clone_session(false, true);
    expect(!sessionCamera.selected, "An unsupported camera must stay off when the first clone appears.");
    sessionCamera.supported = true;
    sessionCamera.update_clone_session(false, false);
    expect(!sessionCamera.selected, "An empty session must leave the camera off.");
    sessionCamera.update_clone_session(false, true);
    expect(sessionCamera.selected, "The first active clone must select Dynamic Camera.");
    sessionCamera.enable({Vec3{1, 2, 3}, Vec3{2, 3, 3}}, Vec3{1, -5, 7}, 56, false, {});
    sessionCamera.renderConfirmed = true;
    sessionCamera.nextAttemptMs = 3000;
    sessionCamera.update_clone_session(true, true);
    expect(sessionCamera.selected && sessionCamera.active && sessionCamera.hasPose &&
           sessionCamera.renderConfirmed && sessionCamera.nextAttemptMs == 3000 && cameraReleases == 0,
           "Adding or removing a clone within the session must preserve the active camera.");
    sessionCamera.set_selected(false);
    expect(!sessionCamera.selected && !sessionCamera.active && !sessionCamera.renderConfirmed &&
           !sessionCamera.hasPose && cameraReleases == 1,
           "Turning Dynamic Camera off manually must release the gameplay view.");
    sessionCamera.update_clone_session(true, true);
    expect(!sessionCamera.selected && cameraReleases == 1,
           "Adding or removing a clone within the session must preserve a manual off selection.");
    sessionCamera.set_selected(true);
    expect(sessionCamera.selected && sessionCamera.nextAttemptMs == 0,
           "Turning Dynamic Camera on manually must allow an immediate attempt.");
    sessionCamera.set_selected(false);
    sessionCamera.update_clone_session(true, false);
    expect(!sessionCamera.selected && cameraReleases == 1,
           "Removing the last clone while Dynamic Camera is off must keep the original view.");
    sessionCamera.update_clone_session(false, true);
    expect(sessionCamera.selected, "A new clone session must select the camera after a manual override.");
    sessionCamera.enable({Vec3{1, 2, 3}, Vec3{2, 3, 3}}, Vec3{1, -5, 7}, 56, false, {});
    sessionCamera.renderConfirmed = true;
    sessionCamera.nextAttemptMs = 3000;
    sessionCamera.update_clone_session(true, false);
    expect(!sessionCamera.selected && !sessionCamera.active && !sessionCamera.renderConfirmed &&
           !sessionCamera.hasPose && sessionCamera.nextAttemptMs == 0 && cameraReleases == 2,
           "Removing the last clone must clear the selection and restore the original camera.");
    sessionCamera.update_clone_session(false, true);
    sessionCamera.hasPose = true;
    sessionCamera.pausedForVehicle = true;
    sessionCamera.update_clone_session(true, false);
    expect(!sessionCamera.selected && !sessionCamera.hasPose && !sessionCamera.pausedForVehicle &&
           cameraReleases == 2, "Ending a paused session must discard its saved camera pose.");

    expect(trainer::ParseHashEntry("0xA1B2C3D4E5F60718") == 0xA1B2C3D4E5F60718ull,
           "Skin models must retain the full 64-bit model key.");
    coop_menu::Menu menu;
    coop_menu::View view{};
    view.protagonist = "Controller 1";
    view.clones[1].devices = {{-1, "Automatic", true}, {1, "Keyboard", true}};
    menu.Update(view);
    using shvi::ui::Action;
    menu.Handle(Action::Open);
    expect(!menu.Layout().empty(), "Opening the co-op menu must produce draw commands.");
    menu.Handle(Action::Down);
    menu.Handle(Action::Down);
    menu.Handle(Action::Select);
    const auto create = menu.Handle(Action::Select);
    expect(create && create->operation == coop_menu::Operation::Create && create->slot == 1,
           "Create must target the selected clone slot.");
    view.clones[1].state = coop_menu::SlotState::Creating;
    menu.Update(view);
    expect(!menu.Handle(Action::Select), "A pending clone must not offer a second create command.");
    menu.Handle(Action::Down);
    menu.Handle(Action::Select);
    const auto assign = menu.Handle(Action::Select);
    expect(assign && assign->operation == coop_menu::Operation::Assign && assign->slot == 1,
           "Assignment must target the selected clone slot.");
    menu.Handle(Action::Back);
    menu.Handle(Action::Back);
    view.clones[1].state = coop_menu::SlotState::Active;
    menu.Update(view);
    menu.Handle(Action::Select);
    const auto remove = menu.Handle(Action::Select);
    expect(remove && remove->operation == coop_menu::Operation::Remove && remove->slot == 1,
           "Remove must target the same slot used for creation and assignment.");
    const auto menu_shows = [&](std::string_view text) {
        const auto layout = menu.Layout();
        return std::any_of(layout.begin(), layout.end(), [&](const auto& item) { return item.text == text; });
    };
    view.clones[1].state = coop_menu::SlotState::Removing;
    menu.Update(view);
    expect(menu_shows("Removing...") && !menu_shows("Remove") && !menu_shows("Create"),
           "A pending removal must show progress in the slot page without offering another remove.");
    expect(!menu.Handle(Action::Select) && menu_shows("Removing..."),
           "Pressing Select again during removal must leave the progress page in place.");
    menu.Handle(Action::Back);
    expect(menu_shows("Removing..."), "A pending removal must also be visible in the main menu.");
    menu.Handle(Action::Select);
    view.clones[1].state = coop_menu::SlotState::Active;
    view.clones[1].removalFailed = true;
    menu.Update(view);
    expect(menu_shows("Retry removal"), "A timeout must offer a retry for the still-active slot.");
    const auto retry = menu.Handle(Action::Select);
    expect(retry && retry->operation == coop_menu::Operation::Remove && retry->slot == 1,
           "Retry must remove the same slot.");
    view.clones[1].state = coop_menu::SlotState::Empty;
    view.clones[1].removalFailed = false;
    menu.Update(view);
    const auto recreate = menu.Handle(Action::Select);
    expect(recreate && recreate->operation == coop_menu::Operation::Create && recreate->slot == 1,
           "After removal the same menu page must offer creation again.");
    shvi::ui::DrawList reticleList;
    coop_menu::Menu::AppendReticle(reticleList, 0.5f, 0.5f, {80, 235, 255, 235}, "P1");
    expect(reticleList.size() == 5, "Reticle helper must emit 4 crosshair ticks and 1 label.");
    expect(std::string(weapon_display_name(0x298D4E30u)) == "Duke 556 (Carbine)" &&
           std::string(weapon_display_name(joaat("WEAPON_UNARMED"))) == "Unarmed",
           "Weapon display names must resolve real GTA VI weapons and unarmed.");
    // Sticky auto-aim & stick-flick target switching test
    skinCandidates.clear();
    const Ref prot{100, 0};
    const Ref foeA{201, 5};
    const Ref foeB{202, 12};
    skinCandidates.push_back(prot);
    skinCandidates.push_back(teammate);
    skinCandidates.push_back(foeA);
    skinCandidates.push_back(foeB);
    Ref lock{};
    std::uint64_t switchMs = 0;
    float aimDx = 0.0f, aimDy = 0.0f;
    const Ref locked1 = update_aim_lock(lock, switchMs, prot, Vec3{0, 0, 0}, 0.0f, 0.0f,
                                        1.0f, 0.0f, 0.0f, 1.0f, 40.0f, prot, clones, false, false, 1000, aimDx, aimDy);
    expect(same(locked1, foeA), "Auto-aim must lock onto the closest non-teammate foe.");
    const Ref locked2 = update_aim_lock(lock, switchMs, prot, Vec3{0, 0, 0}, 0.1f, 0.0f,
                                        1.0f, 0.0f, 0.0f, 1.0f, 40.0f, prot, clones, false, false, 1200, aimDx, aimDy);
    expect(same(locked2, foeA), "Sticky auto-aim must hold the current lock while aiming.");
    const Ref locked3 = update_aim_lock(lock, switchMs, prot, Vec3{0, 0, 0}, 0.0f, 0.9f,
                                        1.0f, 0.0f, 0.0f, 1.0f, 40.0f, prot, clones, false, false, 1500, aimDx, aimDy);
    expect(same(locked3, foeB), "Flicking the right stick must switch auto-aim to another target.");
    // Controller menu navigation + host_gamepad D-pad/Back/B/L3/R3 mapping test
    const auto menuPad = host_gamepad({0x0000000000003048ull, 0}); // B(0x8) | UP(0x40) | L3(0x1000) | R3(0x2000)
    expect((menuPad.wButtons & (kXInputB | kXInputDpadUp | kXInputLeftThumb | kXInputRightThumb)) ==
           (kXInputB | kXInputDpadUp | kXInputLeftThumb | kXInputRightThumb),
           "host_gamepad must decode B, D-Pad Up, L3, and R3 for controller menu navigation.");
    GamepadMenuPoller poller{};
    XInputState menuPads[4]{};
    menuPads[0].Gamepad = menuPad;
    const bool menuConn[4]{true, false, false, false};
    const auto ev1 = poller.poll(menuPads, menuConn, joy, 1000);
    expect(ev1.toggleMenu && ev1.up && ev1.back, "L3+R3 must toggle menu and D-pad/B must trigger edge events.");
    const auto ev2 = poller.poll(menuPads, menuConn, joy, 1050);
    expect(!ev2.toggleMenu && !ev2.up && !ev2.back, "Held menu buttons must not immediately repeat.");
    const auto ev3 = poller.poll(menuPads, menuConn, joy, 1350);
    expect(ev3.up && !ev3.toggleMenu && !ev3.back, "Held D-Pad Up must auto-repeat after the initial delay.");
    menuPads[0].Gamepad = {};
    poller.poll(menuPads, menuConn, joy, 1400);
    menuPads[0].Gamepad.wButtons = kXInputRightShoulder | kXInputDpadLeft;
    menuPads[0].Gamepad.sThumbLY = 30000;
    const auto ev4 = poller.poll(menuPads, menuConn, joy, 1500, true);
    expect(ev4.toggleMenu && !ev4.up, "RB+D-Pad Left must toggle menu and Left Stick must be ignored in Testing live control.");
    std::puts("All co-op regression checks passed.");
}
