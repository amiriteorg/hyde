import Foundation
import GameController
import Combine

/// Controller-first input bridge supporting Xbox, PlayStation DualSense, MFi pads,
/// hardware keyboards, and touch dual-stick fallback per Docs/GDD.md ("Controls and UI").
final class HydeInputController: ObservableObject {
    @Published var controllerConnected: Bool = false
    @Published var controllerName: String = "Touch / Keyboard"

    // Continuous movement & camera axes (-1...1)
    var moveX: Float = 0
    var moveY: Float = 0
    var lookX: Float = 0
    var lookY: Float = 0

    // Touch fallback axes merged with controller axes
    var touchMoveX: Float = 0
    var touchMoveY: Float = 0
    var touchLookDeltaX: Float = 0
    var touchLookDeltaY: Float = 0

    // Keyboard axes
    var keyMoveX: Float = 0
    var keyMoveY: Float = 0

    // Event callbacks
    var onPrimaryInteract: (() -> Void)?
    var onSecondaryInteract: (() -> Void)?
    var onBackOrDrop: (() -> Void)?
    var onToggleBoard: (() -> Void)?
    var onToggleSneak: (() -> Void)?
    var onSwapShoulder: (() -> Void)?
    var onToggleTorch: (() -> Void)?
    var onToggleFocus: (() -> Void)?
    var onUseToolOrAttack: (() -> Void)?
    var onEavesdropStalk: (() -> Void)?
    var onTogglePhone: (() -> Void)?
    var onToggleDisguiseWheel: (() -> Void)?
    var onCycleItem: ((Int) -> Void)?
    var onPause: (() -> Void)?

    private var observers: [NSObjectProtocol] = []

    init() {
        setupNotifications()
        attachExistingControllers()
    }

    deinit {
        for obs in observers {
            NotificationCenter.default.removeObserver(obs)
        }
    }

    func combinedMove() -> (Float, Float) {
        let x = max(-1, min(1, moveX + touchMoveX + keyMoveX))
        let y = max(-1, min(1, moveY + touchMoveY + keyMoveY))
        return (x, y)
    }

    func consumeLookDelta() -> (Float, Float) {
        let dx = lookX * 0.045 + touchLookDeltaX
        let dy = lookY * 0.032 + touchLookDeltaY
        touchLookDeltaX = 0
        touchLookDeltaY = 0
        return (dx, dy)
    }

    private func setupNotifications() {
        let c1 = NotificationCenter.default.addObserver(
            forName: .GCControllerDidConnect, object: nil, queue: .main
        ) { [weak self] note in
            if let ctrl = note.object as? GCController {
                self?.bindController(ctrl)
            }
        }
        let c2 = NotificationCenter.default.addObserver(
            forName: .GCControllerDidDisconnect, object: nil, queue: .main
        ) { [weak self] _ in
            self?.refreshControllerStatus()
        }
        observers = [c1, c2]
    }

    private func attachExistingControllers() {
        for ctrl in GCController.controllers() {
            bindController(ctrl)
        }
        refreshControllerStatus()
    }

    private func refreshControllerStatus() {
        // Only treat controllers with a real extendedGamepad (Xbox, DualSense, MFi) as connected pads;
        // ignore keyboard-only GCController entries so touch controls stay available on iPad.
        if let first = GCController.controllers().first(where: { $0.extendedGamepad != nil }) {
            controllerConnected = true
            controllerName = first.vendorName ?? "Game Controller"
        } else {
            controllerConnected = false
            controllerName = "Touch / Keyboard"
            moveX = 0; moveY = 0; lookX = 0; lookY = 0
        }
    }

    private func bindController(_ ctrl: GCController) {
        refreshControllerStatus()
        guard let pad = ctrl.extendedGamepad else { return }

        pad.leftThumbstick.valueChangedHandler = { [weak self] _, x, y in
            self?.moveX = abs(x) > 0.12 ? x : 0
            self?.moveY = abs(y) > 0.12 ? y : 0
        }
        pad.rightThumbstick.valueChangedHandler = { [weak self] _, x, y in
            self?.lookX = abs(x) > 0.12 ? x : 0
            self?.lookY = abs(y) > 0.12 ? y : 0
        }
        pad.leftThumbstickButton?.pressedChangedHandler = { [weak self] _, _, pressed in
            if pressed { self?.onToggleSneak?() }
        }
        pad.rightThumbstickButton?.pressedChangedHandler = { [weak self] _, _, pressed in
            if pressed { self?.onSwapShoulder?() }
        }
        pad.buttonA.pressedChangedHandler = { [weak self] _, _, pressed in
            if pressed { self?.onPrimaryInteract?() }
        }
        pad.buttonB.pressedChangedHandler = { [weak self] _, _, pressed in
            if pressed { self?.onBackOrDrop?() }
        }
        pad.buttonX.pressedChangedHandler = { [weak self] _, _, pressed in
            if pressed { self?.onSecondaryInteract?() }
        }
        pad.buttonY.pressedChangedHandler = { [weak self] _, _, pressed in
            if pressed { self?.onToggleBoard?() }
        }
        pad.leftShoulder.pressedChangedHandler = { [weak self] _, _, pressed in
            if pressed { self?.onEavesdropStalk?() }
        }
        pad.rightShoulder.pressedChangedHandler = { [weak self] _, _, pressed in
            if pressed { self?.onToggleTorch?() }
        }
        pad.leftTrigger.pressedChangedHandler = { [weak self] _, _, pressed in
            if pressed { self?.onToggleFocus?() }
        }
        pad.rightTrigger.pressedChangedHandler = { [weak self] _, _, pressed in
            if pressed { self?.onUseToolOrAttack?() }
        }
        pad.dpad.up.pressedChangedHandler = { [weak self] _, _, pressed in
            if pressed { self?.onTogglePhone?() }
        }
        pad.dpad.down.pressedChangedHandler = { [weak self] _, _, pressed in
            if pressed { self?.onToggleDisguiseWheel?() }
        }
        pad.dpad.left.pressedChangedHandler = { [weak self] _, _, pressed in
            if pressed { self?.onCycleItem?(-1) }
        }
        pad.dpad.right.pressedChangedHandler = { [weak self] _, _, pressed in
            if pressed { self?.onCycleItem?(1) }
        }
        pad.buttonMenu.pressedChangedHandler = { [weak self] _, _, pressed in
            if pressed { self?.onPause?() }
        }
    }
}
