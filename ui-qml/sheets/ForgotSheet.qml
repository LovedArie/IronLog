import QtQuick

// AC-4 for now: forgot password, before photos exist (F21).
// The recovery code that resets a password by yourself arrives with photo
// encryption (arc42 §8.14). Until then the server admin resets the account
// (docs/ROLLOUT.md "Someone forgot their password") — nothing is lost,
// because every signed-in device still holds the whole log.
Sheet {
    id: root
    title: "Forgot your password?"

    Txt { width: parent.width; text: "Ask the server admin to reset your account. Then join again with the same username and a new password." }
    Card {
        accent: "info"
        Txt { width: parent.width; text: "Nothing is lost: every device that's still signed in keeps the whole log, and it uploads again on the next sync." }
    }
    Txt {
        width: parent.width; kind: "caption"; muted: true
        text: "A recovery code you can use yourself comes with progress photos."
    }

    footer: [ Btn { fill: true; text: "OK"; onClicked: root.close() } ]
}
