# Third-party notices

The root MIT license covers original Bili10 code. Existing third-party notices and licenses take precedence for the following components.

| Component | Location | License and source |
| --- | --- | --- |
| Nayuki QR Code generator (C) | `native/vendor/qrcodegen.c`, `qrcodegen.h` | MIT; copyright and full notice retained in the sources and `native/assets/QR-LICENSE.txt`. [Upstream](https://github.com/nayuki/QR-Code-generator). Source hashes: `native/vendor/SOURCE.json`. |
| Qt 4.8.6 QML parser | `tools/qt4-qml-parser/qdeclarativejs*` | Qt's original LGPL 2.1 / GPL notices and exception are retained. This project uses the LGPL option for this host-only checker. Full texts: `tools/qt4-qml-parser/LICENSE.LGPL` and `LGPL_EXCEPTION.txt`. [Upstream](https://github.com/qt/qt/tree/v4.8.6/src/declarative/qml/parser). Source hashes: `SOURCE.json` in that directory. Not linked into the application. |
| Mozilla CA certificate bundle converted by curl | `native/assets/cacert.pem` | MPL 2.0. [Bundle origin](https://curl.se/docs/caextract.html), [license](https://www.mozilla.org/MPL/2.0/). Retrieval date, bundle version and digest: `native/assets/CERTIFICATES.txt`. |

BlackBerry/QNX SDK, Cascades and system multimedia libraries are external build/runtime dependencies governed by their own terms. The repository contains neither the SDK nor the deployment JARs.
