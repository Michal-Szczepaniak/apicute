/*

This file is part of apicute.
Copyright 2026, Michał Szczepaniak <m.szczepaniak.000@gmail.com>

apicute is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

apicute is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with apicute. If not, see <http://www.gnu.org/licenses/>.

*/

#include <QFontDatabase>
#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include "workspace.h"
#include "requesttreemodel.h"
#include "httpclient.h"
#include "formatter.h"
#include "syntaxhighlighter.h"
#include "structuredtreemodel.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setOrganizationName("apicute");
    app.setApplicationName("apicute");
    app.setApplicationVersion(APP_VERSION);

    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
        QQuickStyle::setStyle("Fusion");
    }

    qmlRegisterUncreatableType<Node>("apicute", 1, 0, "Node", "Node is created by the tree model");
    qmlRegisterUncreatableType<Folder>("apicute", 1, 0, "Folder", "Folder is created by the tree model");
    qmlRegisterUncreatableType<Request>("apicute", 1, 0, "Request", "Request is created by the tree model");
    qmlRegisterUncreatableType<Response>("apicute", 1, 0, "Response", "Response is created by the http client");
    qmlRegisterUncreatableType<Environment>("apicute", 1, 0, "Environment", "Environment is created by the workspace");
    qmlRegisterType<SyntaxHighlighter>("apicute", 1, 0, "SyntaxHighlighter");
    qmlRegisterType<StructuredTreeModel>("apicute", 1, 0, "StructuredTreeModel");
    qmlRegisterUncreatableType<KeyValueModel>("apicute", 1, 0, "KeyValueModel", "KeyValueModel belongs to a request");

    Workspace workspace;
    workspace.openLast();
    RequestTreeModel treeModel(&workspace);
    HttpClient httpClient(&workspace);
    Formatter formatter;

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("workspace", &workspace);
    engine.rootContext()->setContextProperty("treeModel", &treeModel);
    engine.rootContext()->setContextProperty("httpClient", &httpClient);
    engine.rootContext()->setContextProperty("formatter", &formatter);
    engine.rootContext()->setContextProperty("fixedFont", QFontDatabase::systemFont(QFontDatabase::FixedFont));
    engine.load(QUrl("qrc:/qml/apicute.qml"));

    if (engine.rootObjects().isEmpty()) {
        return -1;
    }

    return app.exec();
}
