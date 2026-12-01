#include <QCoreApplication>
#include <QFile>
#include <iostream>
#include "private/qdeclarativejsparser_p.h"
#include "private/qdeclarativejslexer_p.h"
#include "private/qdeclarativejsnodepool_p.h"

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    bool allOk = argc > 1;
    for (int i = 1; i < argc; ++i) {
        QFile file(QString::fromLocal8Bit(argv[i]));
        if (!file.open(QIODevice::ReadOnly)) return 2;
        QDeclarativeJS::Engine engine;
        QDeclarativeJS::NodePool pool(file.fileName(), &engine);
        QDeclarativeJS::Lexer lexer(&engine);
        const QString source = QString::fromUtf8(file.readAll());
        lexer.setCode(source, 1);
        QDeclarativeJS::Parser parser(&engine);
        bool ok = parser.parse();
        const QList<QDeclarativeJS::DiagnosticMessage> messages = parser.diagnosticMessages();
        for (int n = 0; n < messages.size(); ++n) {
            const QDeclarativeJS::DiagnosticMessage &message = messages.at(n);
            std::cout << argv[i] << ':' << message.loc.startLine << ':' << message.loc.startColumn
                      << ' ' << message.message.toStdString() << std::endl;
            if (message.isError()) ok = false;
        }
        if (ok) std::cout << argv[i] << ": Qt 4.8.6 grammar PASS" << std::endl;
        allOk = allOk && ok;
    }
    return allOk ? 0 : 1;
}
