import QtQuick
import QtTest

// ORDER 346f-5, audit 343 U32: ImageStackView keeps the selected wallpaper when it cannot use it, says why through
// `problem`, and switches to the default wallpaper only when the person chooses it.
// This runs the real ImageStackView.qml (copied by run-tests.sh) against test stand-ins for the plasma-workspace module
// and the media components. It proves the logic of the stack view; it does not render the message (WallpaperProblem.qml)
// or load the real backend.
TestCase {
    id: test
    name: "ImageStackView problem"
    width: 400; height: 300
    visible: true
    when: windowShown

    Component { id: iface; QtObject { property bool loading: true; property color accentColor: "transparent" } }

    function make(source) {
        var comp = Qt.createComponent("ImageStackView.qml");
        compare(comp.status, Component.Ready, comp.errorString());
        var wi = createTemporaryObject(iface, test);
        var view = createTemporaryObject(comp, test, {
            "fillMode": 2, "configColor": "#ffffff", "blur": false, "sourceSize": Qt.size(400, 300),
            "wallpaperInterface": wi, "width": 400, "height": 300, "source": source });
        verify(view, "view created");
        view.loadImageImmediately();
        return view;
    }

    function test_unknown_provider_keeps_the_selection() {
        var view = make("mystery:/not/a/provider");
        compare(view.mediaProxy.defaultsCalls, 0, "the default wallpaper was not taken behind the person's back");
        compare(String(view.mediaProxy.source), "mystery:/not/a/provider", "the selection is kept");
        compare(view.problem, "unknown-provider");
        compare(view.problemSource, "mystery:/not/a/provider");
        compare(view.wallpaperInterface.loading, false, "the splash is not held waiting");
    }

    function test_default_only_on_the_persons_choice() {
        var view = make("mystery:/not/a/provider");
        view.useDefaultWallpaper();
        compare(view.mediaProxy.defaultsCalls, 1);
        compare(view.problem, "");
        compare(String(view.mediaProxy.source), "file:///default.png");
    }

    function test_unloadable_picture_is_told_not_replaced() {
        var view = make("file:///broken.png");
        compare(view.mediaProxy.defaultsCalls, 0, "the default wallpaper was not taken behind the person's back");
        compare(String(view.mediaProxy.source), "file:///broken.png");
        tryCompare(view, "problem", "load-error");
        compare(view.problemSource, "file:///broken.png");
    }

    function test_normal_picture_unchanged() {
        var view = make("file:///ok.png");
        compare(view.problem, "");
        compare(view.mediaProxy.defaultsCalls, 0);
        verify(view.currentItem, "the picture is on the stack");
        compare(view.wallpaperInterface.loading, false);
    }

    function test_nothing_selected_uses_the_designed_defaults() {
        var view = make("");
        compare(view.problem, "");
        compare(view.mediaProxy.defaultsCalls, 1, "an empty selection starts from the single-image defaults, as before");
    }

    function test_problem_clears_when_a_good_picture_is_chosen() {
        var view = make("mystery:/x");
        compare(view.problem, "unknown-provider");
        view.mediaProxy.source = "file:///ok.png";
        view.loadImageImmediately();
        compare(view.problem, "");
        compare(view.mediaProxy.defaultsCalls, 0);
    }
}
