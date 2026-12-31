import UIKit
import WebKit

@main
final class AppDelegate: UIResponder, UIApplicationDelegate {
    var window: UIWindow?
    private let game = GameViewController()

    func application(_ application: UIApplication,
                     didFinishLaunchingWithOptions options: [UIApplication.LaunchOptionsKey: Any]?) -> Bool {
        let root = UIWindow(frame: UIScreen.main.bounds)
        root.rootViewController = game
        window = root
        root.makeKeyAndVisible()
        return true
    }

    func applicationDidEnterBackground(_ application: UIApplication) {
        game.web.evaluateJavaScript("window.dispatchEvent(new Event('pagehide'))")
    }

    func applicationWillEnterForeground(_ application: UIApplication) {
        game.web.evaluateJavaScript("window.dispatchEvent(new PageTransitionEvent('pageshow',{persisted:true}))")
    }
}

final class GameViewController: UIViewController, WKNavigationDelegate, WKScriptMessageHandler {
    override var prefersStatusBarHidden: Bool { true }
    override var prefersHomeIndicatorAutoHidden: Bool { true }
    private(set) var web: WKWebView!
    private let origin = URL(string: "https://aridlin.pl/rookfall/")!

    override func viewDidLoad() {
        super.viewDidLoad()
        view.backgroundColor = .black
        let config = WKWebViewConfiguration()
        config.allowsInlineMediaPlayback = true
        config.mediaTypesRequiringUserActionForPlayback = []
        config.userContentController.add(self, name: "restart")
        web = WKWebView(frame: .zero, configuration: config)
        web.navigationDelegate = self
        web.scrollView.isScrollEnabled = false
        web.scrollView.contentInsetAdjustmentBehavior = .never
        web.translatesAutoresizingMaskIntoConstraints = false
        view.addSubview(web)
        let bounds = view.safeAreaLayoutGuide
        NSLayoutConstraint.activate([
            web.leadingAnchor.constraint(equalTo: bounds.leadingAnchor),
            web.trailingAnchor.constraint(equalTo: bounds.trailingAnchor),
            web.topAnchor.constraint(equalTo: bounds.topAnchor),
            web.bottomAnchor.constraint(equalTo: bounds.bottomAnchor)
        ])
        loadGame()
    }

    private func loadGame() {
        let file = Bundle.main.url(forResource: "game", withExtension: "html")!
        // The build embeds its runtime and music. Only online services use this base URL.
        web.load(try! Data(contentsOf: file, options: .mappedIfSafe), mimeType: "text/html",
                 characterEncodingName: "utf-8", baseURL: origin)
    }

    private func loadFlight(_ url: URL) {
        let items = URLComponents(url: url, resolvingAgainstBaseURL: false)?.queryItems ?? []
        // Only these fixed switches can enter the inline document.
        let requested = Set(items.filter { $0.value == "1" }.map { $0.name })
        var flags = "story=1"
        if requested.contains("black-sun") {
            flags += "&black-sun=1"
            if requested.contains("preview") { flags += "&preview=1" }
        } else if requested.contains("menu") {
            flags += "&menu=1"
        }
        let path = Bundle.main.url(forResource: "flight", withExtension: "html")!
        let page = try! String(contentsOf: path, encoding: .utf8)
        web.loadHTMLString(page.replacingOccurrences(of: "__FLIGHT_PARAMETERS__", with: flags), baseURL: origin)
    }

    func webViewWebContentProcessDidTerminate(_ webView: WKWebView) { loadGame() }

    func userContentController(_ controller: WKUserContentController, didReceive message: WKScriptMessage) {
        if message.name == "restart" && message.frameInfo.isMainFrame { loadGame() }
    }

    func webView(_ webView: WKWebView, decidePolicyFor action: WKNavigationAction,
                 decisionHandler: @escaping (WKNavigationActionPolicy) -> Void) {
        guard let url = action.request.url else { decisionHandler(.cancel); return }
        if action.navigationType == .other && (url == origin || url.absoluteString == "about:blank") {
            decisionHandler(.allow)
            return
        }
        decisionHandler(.cancel)
        if action.targetFrame?.isMainFrame == true, action.sourceFrame.isMainFrame,
           url.scheme == origin.scheme, url.host == origin.host, url.port == origin.port,
           url.path == origin.path + (origin.path.hasSuffix("/") ? "" : "/") + "slipstream/index.html" {
            loadFlight(url)
            return
        }
        if url.scheme == "https", url.host == "github.com", url.path.hasPrefix("/aridlin/rookfall/releases/") {
            UIApplication.shared.open(url)
        } else if url.absoluteString.hasPrefix("data:image/png;base64,"),
                  let bytes = Data(base64Encoded: String(url.absoluteString.dropFirst("data:image/png;base64,".count))),
                  let image = UIImage(data: bytes) {
            let share = UIActivityViewController(activityItems: [image], applicationActivities: nil)
            share.popoverPresentationController?.sourceView = webView
            present(share, animated: true)
        }
    }

    #if targetEnvironment(simulator)
    private var smokeStep = 0

    func webView(_ webView: WKWebView, didFinish navigation: WKNavigation!) {
        if ProcessInfo.processInfo.arguments.contains("-smoke") { checkFrame() }
    }

    private func checkFrame() {
        web.evaluateJavaScript("""
        (() => {
          const c = document.querySelector('canvas');
          const gl = c?.getContext('webgl2');
          if (!gl || gl.isContextLost() || c.width <= 320) return false;
          if (\(smokeStep) === 1) return c.dataset.phase === 'room';
          if (\(smokeStep) === 3) return c.dataset.phase === 'menu';
          if (!window.Module?._gameScreen) return false;
          localStorage.setItem('rookfall.smoke', '1');
          localStorage.removeItem('rookfall.smoke');
          return Module._gameScreen() >= 0;
        })()
        """) { result, _ in
            if result as? Bool == true {
                let step = self.smokeStep
                guard step < 5 else { return }
                self.smokeStep += 1
                let file = FileManager.default.urls(for: .documentDirectory, in: .userDomainMask)[0]
                    .appendingPathComponent(["started", "flight", "story-return", "menu", "returned"][step])
                try? Data("ready".utf8).write(to: file)
                if step == 0 {
                    self.web.evaluateJavaScript("location.assign('slipstream/index.html?story=1&black-sun=1&preview=1')")
                } else if step == 2 {
                    self.web.evaluateJavaScript("location.assign('slipstream/index.html?story=1&menu=1')")
                } else if step == 1 || step == 3 {
                    self.web.evaluateJavaScript("Module.leave()")
                }
            } else {
                DispatchQueue.main.asyncAfter(deadline: .now()+0.5) { self.checkFrame() }
            }
        }
    }
    #endif
}
