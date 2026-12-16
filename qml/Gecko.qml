// SPDX-License-Identifier: MIT
// Gecko: the screen goes charcoal-dark, two green eyes blink open and a small gecko comes out of the dark.
// Each visit is a little scene: it climbs the wall, chases a firefly, hangs upside down or just sits and
// stares. Then it slips off an edge, the screen stays dark a while, and the eyes open somewhere else.
import QtQuick

Rectangle {
    id: root
    color: "#111214"

    // the gecko's size unit: at normal size, about a quarter of the screen height from nose to tail tip;
    // geckoScale is the size chosen in the settings (1 = normal)
    readonly property real u: Math.max(2, Math.min(width, height) * 0.0072 * geckoScale)

    function rand(a, b) { return a + Math.random() * (b - a) }
    function ease(f) { return f * f * (3 - 2 * f) }

    // The tail as a row of shrinking dots; "curl" winds the tip into a spiral
    function tailPoints(curl, sway) {
        const n = 18, seg = 1.05 * u
        let x = 0, y = 5.6 * u, a = Math.PI / 2
        const points = []
        for (let i = 0; i < n; i++) {
            const f = i / (n - 1)
            a += sway * 0.07 * Math.sin(f * Math.PI) + curl * Math.pow(f, 1.6) * 0.75
            x += Math.cos(a) * seg
            y += Math.sin(a) * seg
            points.push({ x: x, y: y, r: (1.5 - 1.2 * f) * u })
        }
        return points
    }

    // ---------------------------------------------------------------- the gecko (seen from above, head up)
    Item {
        id: gecko
        width: 0; height: 0                  // (0, 0) is the middle of the body; rotation 0 = facing up
        property real bodyOpacity: 0         // the body comes out of the dark after the eyes
        property real eyesShown: 0
        property real eyesOpen: 0            // 0 = lids closed
        property real tongue: 0
        property real tailCurl: 0
        property real legPhase: 0
        property real sway: 0
        property var tail: root.tailPoints(tailCurl, sway)

        readonly property color skin: "#3f8f52"
        readonly property color spots: "#8fd18a"

        Item {
            opacity: gecko.bodyOpacity

            Repeater {
                model: 18
                delegate: Rectangle {
                    required property int index
                    readonly property var p: gecko.tail[index]
                    x: p.x - p.r; y: p.y - p.r
                    width: 2 * p.r; height: 2 * p.r; radius: p.r
                    color: gecko.skin
                }
            }

            // legs: an arm from the shoulder or hip, with three splayed toes; diagonal pairs step together
            component Leg: Item {
                id: leg
                property real base: 0        // degrees; 0 points right
                property real swing: 0
                rotation: base + swing
                Rectangle { x: 0; y: -0.55 * root.u; width: 4.2 * root.u; height: 1.1 * root.u; radius: 0.55 * root.u; color: gecko.skin }
                Repeater {
                    model: 3
                    delegate: Rectangle {
                        required property int index
                        readonly property real a: (index - 1) * 0.6
                        x: 4.2 * root.u + Math.cos(a) * 0.9 * root.u - 0.45 * root.u
                        y: Math.sin(a) * 0.9 * root.u - 0.45 * root.u
                        width: 0.9 * root.u; height: 0.9 * root.u; radius: 0.45 * root.u
                        color: gecko.spots
                    }
                }
            }
            readonly property real step: 24 * Math.sin(gecko.legPhase)
            Leg { x: 2.4 * root.u; y: -3.2 * root.u; base: -40; swing: parent.step }
            Leg { x: -2.4 * root.u; y: 3.6 * root.u; base: 140; swing: parent.step }
            Leg { x: -2.4 * root.u; y: -3.2 * root.u; base: 220; swing: parent.step }
            Leg { x: 2.4 * root.u; y: 3.6 * root.u; base: 40; swing: parent.step }

            Rectangle {      // body
                x: -3 * root.u; y: -5 * root.u; width: 6 * root.u; height: 11.5 * root.u; radius: 3 * root.u
                color: gecko.skin
                Repeater {
                    model: [[1.6, 2.4], [3.6, 4.6], [1.9, 7.2], [3.9, 9.0]]
                    delegate: Rectangle {
                        required property var modelData
                        x: modelData[0] * root.u; y: modelData[1] * root.u
                        width: 0.9 * root.u; height: 0.9 * root.u; radius: 0.45 * root.u
                        color: gecko.spots; opacity: 0.55
                    }
                }
            }
            Rectangle {      // tongue, out from the snout
                x: -0.25 * root.u; y: -11.2 * root.u - height
                width: 0.5 * root.u; height: gecko.tongue * 3.6 * root.u; radius: 0.25 * root.u
                color: "#ff7a98"; visible: gecko.tongue > 0.02
            }
            Rectangle {      // head
                x: -2.6 * root.u; y: -11.4 * root.u; width: 5.2 * root.u; height: 6.6 * root.u; radius: 2.6 * root.u
                color: gecko.skin
            }
        }

        // the eyes glow in the dark even before the body can be seen
        Repeater {
            model: [-1, 1]
            delegate: Item {
                required property var modelData
                x: modelData * 2.25 * root.u; y: -8.9 * root.u
                opacity: gecko.eyesShown
                Rectangle {
                    x: -2.6 * root.u; y: -2.6 * root.u; width: 5.2 * root.u; height: 5.2 * root.u; radius: 2.6 * root.u
                    color: "#7dff5a"; opacity: 0.16 * gecko.eyesOpen
                }
                Item {
                    transform: Scale { yScale: Math.max(0.04, gecko.eyesOpen) }
                    Rectangle {
                        x: -root.u; y: -root.u; width: 2 * root.u; height: 2 * root.u; radius: root.u
                        color: "#a8ff6e"
                        Rectangle {      // slit pupil
                            anchors.centerIn: parent
                            width: 0.28 * root.u; height: 1.5 * root.u; radius: 0.14 * root.u
                            color: "#1b2a12"
                        }
                    }
                }
            }
        }
    }

    // ---------------------------------------------------------------- a firefly to chase
    Item {
        id: firefly
        width: 0; height: 0
        property real shown: 0
        property real heading: 0
        property real time: 0
        opacity: shown * (0.75 + 0.25 * Math.sin(time * 7))
        Rectangle {
            x: -3 * root.u; y: -3 * root.u; width: 6 * root.u; height: 6 * root.u; radius: 3 * root.u
            color: "#e9ff8a"; opacity: 0.22
        }
        Rectangle {
            x: -0.7 * root.u; y: -0.7 * root.u; width: 1.4 * root.u; height: 1.4 * root.u; radius: 0.7 * root.u
            color: "#f6ffc4"
        }
        function wander(dt) {
            time += dt
            heading += (Math.random() - 0.5) * 6 * dt
            // turn back toward the middle when close to an edge
            const m = 18 * root.u
            if (x < m || x > root.width - m || y < m || y > root.height - m)
                heading = Math.atan2(root.height / 2 - y, root.width / 2 - x) + (Math.random() - 0.5)
            x += Math.cos(heading) * 9 * root.u * dt
            y += Math.sin(heading) * 9 * root.u * dt
        }
    }

    // ---------------------------------------------------------------- the director: a queue of small actions
    property var queue: []
    property var action: null

    FrameAnimation {
        running: root.width > 0 && root.height > 0
        onTriggered: {
            const dt = Math.min(frameTime, 0.1)
            if (firefly.shown > 0)
                firefly.wander(dt)
            if (!root.action) {
                if (root.queue.length === 0)
                    root.planScene()
                root.action = root.queue.shift()
                if (root.action.start)
                    root.action.start(root.action)
            }
            if (root.action.update(root.action, dt))
                root.action = null
        }
    }

    function wait(seconds) {
        queue.push({ t: 0, update: (a, dt) => (a.t += dt) >= seconds })
    }
    function tween(target, property, to, seconds) {
        queue.push({
            t: 0,
            start: a => { a.from = target[property] },
            update: (a, dt) => {
                a.t += dt
                const f = Math.min(1, a.t / seconds)
                target[property] = a.from + (to - a.from) * ease(f)
                return f >= 1
            }
        })
    }
    function call(fn) {
        queue.push({ update: () => { fn(); return true } })
    }
    // Walk in quick dashes with pauses, like a real gecko; target() gives the destination when the walk starts
    // (so it can follow the firefly). maxDistance stops the walk early.
    function walk(target, maxDistance) {
        queue.push({
            start: a => {
                a.to = target()
                a.dash = rand(6, 14) * u
                a.pause = 0
                a.walked = 0
            },
            update: (a, dt) => {
                if (a.pause > 0) {
                    a.pause -= dt
                    return false
                }
                const dx = a.to.x - gecko.x, dy = a.to.y - gecko.y
                const distance = Math.hypot(dx, dy)
                if (distance < 0.6 * u || (maxDistance && a.walked >= maxDistance))
                    return true
                const wanted = Math.atan2(dx, -dy) * 180 / Math.PI
                const turn = ((wanted - gecko.rotation + 540) % 360) - 180
                gecko.rotation += Math.max(-420 * dt, Math.min(420 * dt, turn))
                if (Math.abs(turn) > 70)
                    return false                       // turn first, then run
                const step = Math.min(distance, 26 * u * dt)
                gecko.x += dx / distance * step
                gecko.y += dy / distance * step
                gecko.legPhase += step / u * 0.85
                gecko.sway = Math.sin(gecko.legPhase)
                a.walked += step
                a.dash -= step
                if (a.dash <= 0) {
                    a.dash = rand(6, 14) * u
                    a.pause = Math.random() < 0.15 ? rand(1.0, 2.0) : rand(0.15, 0.7)
                }
                return false
            }
        })
    }

    function blink() {
        tween(gecko, "eyesOpen", 0, 0.1)
        tween(gecko, "eyesOpen", 1, 0.16)
    }
    function flickTongue() {
        for (let i = 0; i < 2; i++) {
            tween(gecko, "tongue", 1, 0.09)
            tween(gecko, "tongue", 0, 0.11)
        }
    }
    function curlTail() {
        tween(gecko, "tailCurl", 1, 1.1)
        wait(1.4)
        tween(gecko, "tailCurl", 0, 1.0)
    }
    function wakeUp(x, y, heading) {
        call(() => {
            gecko.x = x; gecko.y = y; gecko.rotation = heading
            gecko.bodyOpacity = 0; gecko.eyesShown = 1; gecko.eyesOpen = 0
            gecko.tongue = 0; gecko.tailCurl = 0; gecko.sway = 0
        })
        wait(0.6)
        tween(gecko, "eyesOpen", 1, 0.45)
        wait(0.9)
        blink()
        wait(0.5)
        tween(gecko, "bodyOpacity", 1, 1.8)
    }
    // Off the nearest edge, then darkness until the next visit
    function leave() {
        walk(() => {
            const out = 30 * u
            const edges = [
                { d: gecko.y, x: gecko.x, y: -out },
                { d: height - gecko.y, x: gecko.x, y: height + out },
                { d: gecko.x, x: -out, y: gecko.y },
                { d: width - gecko.x, x: width + out, y: gecko.y }
            ]
            edges.sort((p, q) => p.d - q.d)
            return { x: edges[0].x, y: edges[0].y }
        })
        call(() => { gecko.eyesShown = 0; gecko.bodyOpacity = 0 })
        wait(rand(2.5, 6))
    }

    function climb() {
        const x = rand(0.15, 0.85) * width
        wakeUp(x, height - 16 * u, 0)
        walk(() => ({ x: x + rand(-0.12, 0.12) * width, y: height * rand(0.55, 0.65) }))
        wait(0.8)
        flickTongue()
        walk(() => ({ x: gecko.x + rand(-0.1, 0.1) * width, y: height * rand(0.3, 0.4) }))
        wait(0.4)
        curlTail()
        walk(() => ({ x: gecko.x + rand(-0.1, 0.1) * width, y: -30 * u }))
        call(() => { gecko.eyesShown = 0; gecko.bodyOpacity = 0 })
        wait(rand(2.5, 6))
    }

    function chase() {
        wakeUp(rand(0.2, 0.8) * width, height - 16 * u, rand(-30, 30))
        call(() => {
            firefly.x = rand(0.25, 0.75) * width
            firefly.y = rand(0.2, 0.5) * height
            firefly.heading = rand(0, 2 * Math.PI)
        })
        tween(firefly, "shown", 1, 1.2)
        for (let i = 0; i < 5; i++) {
            walk(() => ({ x: firefly.x, y: firefly.y }), rand(10, 22) * u)
            wait(rand(0.2, 0.8))
        }
        walk(() => ({ x: firefly.x, y: firefly.y + 8 * u }), 30 * u)
        flickTongue()
        tween(firefly, "shown", 0, 0.25)            // got it
        wait(1.2)
        blink()
        wait(0.6)
        leave()
    }

    function hang() {
        const x = rand(0.15, 0.85) * width
        wakeUp(x, 16 * u, 180)                      // head down, hanging from the top
        walk(() => ({ x: x + rand(-0.05, 0.05) * width, y: height * rand(0.22, 0.3) }))
        wait(1.0)
        tween(gecko, "rotation", 168, 1.2)
        tween(gecko, "rotation", 192, 2.0)
        tween(gecko, "rotation", 180, 1.2)
        blink()
        flickTongue()
        wait(1.5)
        walk(() => ({ x: gecko.x, y: -30 * u }))
        call(() => { gecko.eyesShown = 0; gecko.bodyOpacity = 0 })
        wait(rand(2.5, 6))
    }

    function stare() {
        const fromLeft = Math.random() < 0.5
        wakeUp(fromLeft ? 16 * u : width - 16 * u, rand(0.3, 0.8) * height, fromLeft ? 90 : 270)
        walk(() => ({ x: rand(0.3, 0.7) * width, y: rand(0.35, 0.65) * height }))
        tween(gecko, "rotation", 0, 0.6)
        wait(2.5)
        blink()
        wait(3.0)
        tween(gecko, "eyesOpen", 0, 0.5)            // a slow blink
        tween(gecko, "eyesOpen", 1, 0.7)
        wait(2.5)
        flickTongue()
        wait(1.0)
        leave()
    }

    property string lastScene: ""
    function planScene() {
        const scenes = ["climb", "chase", "hang", "stare"]
        let next = scenes[Math.floor(Math.random() * scenes.length)]
        if (next === lastScene)
            next = scenes[(scenes.indexOf(next) + 1) % scenes.length]
        lastScene = next
        if (next === "climb") climb()
        else if (next === "chase") chase()
        else if (next === "hang") hang()
        else stare()
    }

    Component.onCompleted: wait(1.0)
}
