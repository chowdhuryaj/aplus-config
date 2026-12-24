import Cocoa
import WebKit

final class AppDelegate: NSObject, NSApplicationDelegate, WKUIDelegate, WKNavigationDelegate, WKDownloadDelegate {
    private var window: NSWindow!
    private var webView: WKWebView!
    private var serverProcess: Process?
    private let serverQueue = DispatchQueue(label: "aplus.server")
    private let serverLock = NSLock()
    private let serverStdin = Pipe() // held open for the app's whole life: the helper stops when it closes
    private let port: Int = 18427
    // Per-launch secret for the helper this app starts. SystemRandomNumberGenerator is cryptographically secure.
    private let token = (0..<32).map { _ in String(format: "%02x", UInt8.random(in: 0...255)) }.joined()

    private func currentServerProcess() -> Process? {
        serverLock.lock()
        defer { serverLock.unlock() }
        return serverProcess
    }

    private func setServerProcess(_ proc: Process?) {
        serverLock.lock()
        serverProcess = proc
        serverLock.unlock()
    }

    private func findRepoRoot() -> URL {
        var dir = Bundle.main.bundleURL.deletingLastPathComponent()
        for _ in 0..<5 {
            if FileManager.default.fileExists(atPath: dir.appendingPathComponent("firmware/flash.py").path) {
                return dir
            }
            dir.deleteLastPathComponent()
        }
        return Bundle.main.bundleURL.deletingLastPathComponent()
    }

    private func serverReachable() -> Bool {
        var addr = sockaddr_in()
        addr.sin_len = UInt8(MemoryLayout<sockaddr_in>.size)
        addr.sin_family = sa_family_t(AF_INET)
        addr.sin_port = in_port_t(port).bigEndian
        addr.sin_addr.s_addr = inet_addr("127.0.0.1")
        let fd = socket(AF_INET, SOCK_STREAM, 0)
        guard fd >= 0 else { return false }
        defer { close(fd) }
        var tv = timeval(tv_sec: 0, tv_usec: 150_000)
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, socklen_t(MemoryLayout<timeval>.size))
        setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, socklen_t(MemoryLayout<timeval>.size))
        return withUnsafePointer(to: &addr) {
            $0.withMemoryRebound(to: sockaddr.self, capacity: 1) {
                connect(fd, $0, socklen_t(MemoryLayout<sockaddr_in>.size)) == 0
            }
        }
    }

    private func startServerProcess() {
        let repo = findRepoRoot()
        let script = repo.appendingPathComponent("firmware/flash.py").path
        let proc = Process()
        let pyCandidates = ["/opt/homebrew/bin/python3", "/usr/local/bin/python3", "/usr/bin/python3"]
        let py = pyCandidates.first { FileManager.default.isExecutableFile(atPath: $0) } ?? "/usr/bin/python3"
        proc.executableURL = URL(fileURLWithPath: py)
        proc.arguments = [script, "--serve", "--port", "\(port)", "--exit-with-parent"]
        var env = ProcessInfo.processInfo.environment
        let home = FileManager.default.homeDirectoryForCurrentUser.path
        env["PATH"] = "/opt/homebrew/bin:\(home)/.local/bin:/usr/local/bin:/usr/bin:/bin"
        env["APLUS_TOKEN"] = token
        proc.environment = env
        proc.standardInput = serverStdin
        proc.standardOutput = FileHandle.nullDevice
        proc.standardError = FileHandle.nullDevice
        do {
            try proc.run()
            setServerProcess(proc)
        } catch {
            NSLog("Failed to launch flash.py: \(error)")
        }
    }

    /// Ensures the helper is listening on serverQueue, optionally reloads the page, and checks whose helper answered.
    private func ensureServerRunning(reload: Bool) {
        serverQueue.async { [self] in
            if !serverReachable() {
                if currentServerProcess()?.isRunning != true {
                    startServerProcess()
                }
                for _ in 0..<120 {
                    if serverReachable() { break }
                    Thread.sleep(forTimeInterval: 0.025)
                }
            }
            DispatchQueue.main.async { [self] in
                if reload {
                    webView.load(URLRequest(url: URL(string: "http://127.0.0.1:\(port)/")!, cachePolicy: .reloadIgnoringLocalCacheData))
                }
                verifyHelper()
            }
        }
    }

    /// Only the helper this launch started knows the token. Any other one (a manual `flash.py --serve`, or one left
    /// by an older build) still works for the page, but it is not ours to stop on quit, so the title says so.
    private func verifyHelper() {
        var req = URLRequest(url: URL(string: "http://127.0.0.1:\(port)/status")!, cachePolicy: .reloadIgnoringLocalCacheData, timeoutInterval: 3)
        req.setValue("Bearer \(token)", forHTTPHeaderField: "Authorization")
        URLSession.shared.dataTask(with: req) { data, _, _ in
            let status = data.flatMap { try? JSONSerialization.jsonObject(with: $0) } as? [String: Any]
            if status?["token_ok"] as? Bool == true {
                DispatchQueue.main.async { self.window.title = "Ploopy A+ Config" }
                return
            }
            NSLog("The helper on port \(self.port) was not started by this launch of A+ Config")
            DispatchQueue.main.async { self.window.title = "Ploopy A+ Config (helper not started by this app)" }
        }.resume()
    }

    private func setupMenus() {
        let mainMenu = NSMenu()

        let appItem = NSMenuItem()
        let appMenu = NSMenu()
        appMenu.addItem(withTitle: "Reload", action: #selector(reloadPage), keyEquivalent: "r")
        appMenu.addItem(.separator())
        appMenu.addItem(withTitle: "Hide A+ Config", action: #selector(NSApplication.hide(_:)), keyEquivalent: "h")
        appMenu.addItem(withTitle: "Quit A+ Config", action: #selector(NSApplication.terminate(_:)), keyEquivalent: "q")
        appItem.submenu = appMenu
        mainMenu.addItem(appItem)

        let editItem = NSMenuItem()
        let editMenu = NSMenu(title: "Edit")
        editMenu.addItem(withTitle: "Undo", action: Selector(("undo:")), keyEquivalent: "z")
        editMenu.addItem(withTitle: "Redo", action: Selector(("redo:")), keyEquivalent: "Z")
        editMenu.addItem(.separator())
        editMenu.addItem(withTitle: "Cut", action: #selector(NSText.cut(_:)), keyEquivalent: "x")
        editMenu.addItem(withTitle: "Copy", action: #selector(NSText.copy(_:)), keyEquivalent: "c")
        editMenu.addItem(withTitle: "Paste", action: #selector(NSText.paste(_:)), keyEquivalent: "v")
        editMenu.addItem(withTitle: "Select All", action: #selector(NSText.selectAll(_:)), keyEquivalent: "a")
        editItem.submenu = editMenu
        mainMenu.addItem(editItem)

        NSApp.mainMenu = mainMenu
    }

    @objc private func reloadPage() {
        ensureServerRunning(reload: true)
    }

    func applicationDidFinishLaunching(_ notification: Notification) {
        setupMenus()

        let rect = NSRect(x: 0, y: 0, width: 1240, height: 860)
        window = NSWindow(
            contentRect: rect,
            styleMask: [.titled, .closable, .miniaturizable, .resizable],
            backing: .buffered,
            defer: false
        )
        window.title = "Ploopy A+ Config"
        window.center()
        window.minSize = NSSize(width: 820, height: 600)
        window.backgroundColor = NSColor(calibratedRed: 0.08, green: 0.09, blue: 0.11, alpha: 1)

        let cfg = WKWebViewConfiguration()
        cfg.preferences.setValue(true, forKey: "developerExtrasEnabled")
        webView = WKWebView(frame: window.contentView!.bounds, configuration: cfg)
        webView.autoresizingMask = [.width, .height]
        webView.uiDelegate = self
        webView.navigationDelegate = self
        webView.setValue(false, forKey: "drawsBackground")
        window.contentView = webView

        window.makeKeyAndOrderFront(nil)
        NSApp.activate(ignoringOtherApps: true)
        ensureServerRunning(reload: true)
    }

    func applicationDidBecomeActive(_ notification: Notification) {
        guard webView != nil else { return }
        ensureServerRunning(reload: false)
    }

    func applicationShouldTerminateAfterLastWindowClosed(_ sender: NSApplication) -> Bool {
        true
    }

    func applicationWillTerminate(_ notification: Notification) {
        // SIGTERM makes flash.py release the A+ and exit. If the app dies without getting here,
        // the closed stdin pipe stops the helper instead (--exit-with-parent).
        if let proc = currentServerProcess(), proc.isRunning {
            proc.terminate()
        }
    }

    // MARK: - WKUIDelegate (native alert, confirm, file picker)

    func webView(_ webView: WKWebView, runJavaScriptAlertPanelWithMessage message: String, initiatedByFrame frame: WKFrameInfo, completionHandler: @escaping () -> Void) {
        let alert = NSAlert()
        alert.messageText = "Ploopy A+ Config"
        alert.informativeText = message
        alert.runModal()
        completionHandler()
    }

    func webView(_ webView: WKWebView, runJavaScriptConfirmPanelWithMessage message: String, initiatedByFrame frame: WKFrameInfo, completionHandler: @escaping (Bool) -> Void) {
        let alert = NSAlert()
        alert.messageText = "Ploopy A+ Config"
        alert.informativeText = message
        alert.addButton(withTitle: "OK")
        alert.addButton(withTitle: "Cancel")
        completionHandler(alert.runModal() == .alertFirstButtonReturn)
    }

    func webView(_ webView: WKWebView, runOpenPanelWith parameters: WKOpenPanelParameters, initiatedByFrame frame: WKFrameInfo, completionHandler: @escaping ([URL]?) -> Void) {
        let panel = NSOpenPanel()
        panel.canChooseFiles = true
        panel.canChooseDirectories = false
        panel.allowsMultipleSelection = parameters.allowsMultipleSelection
        panel.beginSheetModal(for: window) { resp in
            completionHandler(resp == .OK ? panel.urls : nil)
        }
    }

    // MARK: - WKNavigationDelegate & WKDownloadDelegate (backup/uf2 downloads)

    func webView(_ webView: WKWebView, decidePolicyFor navigationAction: WKNavigationAction, decisionHandler: @escaping (WKNavigationActionPolicy) -> Void) {
        if navigationAction.shouldPerformDownload {
            decisionHandler(.download)
            return
        }
        // Only the helper's own pages load here. Web links open in the browser. Everything else (file:, custom
        // schemes that would launch other apps) is dropped. Nothing is bundled as local HTML, so file: is never needed.
        guard let url = navigationAction.request.url, let scheme = url.scheme?.lowercased() else {
            decisionHandler(.cancel)
            return
        }
        if scheme == "http", url.host == "127.0.0.1" || url.host == "localhost", url.port == port {
            decisionHandler(.allow)
            return
        }
        if scheme == "about" { // about:blank and about:srcdoc frames carry no outside content
            decisionHandler(.allow)
            return
        }
        if scheme == "http" || scheme == "https" {
            NSWorkspace.shared.open(url)
        }
        decisionHandler(.cancel)
    }

    func webView(_ webView: WKWebView, navigationAction: WKNavigationAction, didBecome download: WKDownload) {
        download.delegate = self
    }

    func download(_ download: WKDownload, decideDestinationUsing response: URLResponse, suggestedFilename: String, completionHandler: @escaping (URL?) -> Void) {
        let panel = NSSavePanel()
        panel.nameFieldStringValue = suggestedFilename
        panel.beginSheetModal(for: window) { resp in
            completionHandler(resp == .OK ? panel.url : nil)
        }
    }
}

let app = NSApplication.shared
app.setActivationPolicy(.regular)
let delegate = AppDelegate()
app.delegate = delegate
app.run()
