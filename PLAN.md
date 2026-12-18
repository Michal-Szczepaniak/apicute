# apicute — plan

Native Qt API client. No webview, no scripting, no cloud, no AI.

## Tech

- Qt 6.5+, QML (Qt Quick Controls, Fusion style unless `QT_QUICK_CONTROLS_STYLE` is set), CMake, C++17
- C++ objects exposed as context properties (`workspace`, `treeModel`, `httpClient`), types registered as `apicute 1.0`
- Qt Network (`QNetworkAccessManager`): all verbs (custom ones via `sendCustomRequest`), HTTP/2, TLS,
  redirects, `QNetworkCookieJar`, `QHttpMultiPart` for form-data
- `yaml-cpp`: YAML pretty-print/tree + Insomnia v5 import (current Insomnia only exports v5 YAML)
- Highlighting: own small `QSyntaxHighlighter` attached to the TextArea's `QQuickTextDocument` (no KF6 dependency)
- JSON: `QJsonDocument`, XML: `QXmlStreamReader`

## Layout

```
+------------------+-------------------------------------------+
| [env: dev v]     | [GET v] [ https://{{host}}/users     ] Send|
| > Auth           | Params | Headers | Body | Auth            |
|     POST login   | ...key/value tables / body editor...      |
| v Users          +-------------------------------------------+
|     GET list     | 200 OK   143 ms   2.1 KB                   |
|     PUT update   | Body | Headers | Cookies                   |
|   GET health     | [Raw] [Pretty] [Tree]                     |
+------------------+-------------------------------------------+
```

- Left: tree of folders/requests, drag & drop, nesting, context menu (new request/folder, rename,
  duplicate, delete), method shown coloured in front of name
- Request editor and response side by side like Insomnia; View menu switches to response below request

## Data model

- `Folder`: name, children, optional folder variables (inherited by children)
- `Request`: name, method, url, params, headers, auth (none/bearer/basic), body
- Body types: none, json, xml, yaml, plain text, form url-encoded, multipart form-data (text or file
  fields), binary file
- Key/value rows: enabled, key, value (form-data rows also: type text/file)
- `Environment`: base environment + switchable sub-environments (dev/prod/...), each a list of variables
- Variable: name, value, optional *source* (see Auto-refresh)

### Variables

`{{name}}` anywhere: url, params, headers, body, auth fields, form fields.
Resolution order: request's folder chain (innermost first) → active sub-environment → base environment.
Unresolved variables are highlighted red in the editor and reported before sending.

### Auto-refresh (token from a request)

Variable may have a source:
- source request (e.g. `Auth/POST login`)
- extract from: response body path (`access_token`, `data.token`, `items[0].id` — JSON; also YAML/XML simple paths),
  response header, or cookie
- refresh when: variable is empty, and/or response status in list (default `401`)

Flow: send request → got 401 → request used a variable with a source → run source request → extract →
store value in environment (persisted) → resend original once. No loops: the source request itself never
triggers refresh. Manual "refresh now" button in the environment editor.

## Storage

Workspace = directory, git friendly, mirrors the tree:

```
~/.local/share/apicute/<workspace>/
    workspace.json          environments, order, settings
    Auth/
        folder.json         folder variables, child order
        login.json          one request per file
    Users/...
```

Last responses kept in memory only. Autosave on change (debounced).

## Response view

- Status line: code + reason (coloured), time, size
- Body: Raw (plain text, HTML stays plain text), Pretty (reformatted + highlighted; JSON/XML/YAML picked from
  `Content-Type`, fallback sniff), Tree (QML `TreeView`, expand/collapse nodes, copy value/path)
- Headers table, Cookies table (from `Set-Cookie`), plus "Save body to file" for binary
- Large bodies: no pretty/tree above a size limit unless asked

## Import

- Insomnia v5 YAML (current export) and v4 JSON (legacy): folders, requests, bodies, headers, params,
  bearer/basic auth, environments. `{{ _.var }}` → `{{var}}`. Scripts/gRPC/websocket skipped with a
  summary of what was dropped.
- Copy as cURL (resolved variables); no cURL paste (user declined)

## Files

```
src/
    main.cpp
    node, folder, request           tree data, json (de)serialization
    keyvaluemodel                   params/headers/form fields list model
    response                        status, timing, headers, cookies, decoded body
    workspace                       load/save directory, autosave
    requesttreemodel                QAbstractItemModel for the sidebar TreeView
    httpclient                      builds and sends requests
    (M3) environment, variableresolver
    (M4) syntaxhighlighter, formatter, structuredtreemodel
    (M5) valueextractor
    (M6) insomniaimporter, copy as cURL in httpclient
qml/
    apicute.qml                     window, menus, splits
    components/                     Sidebar, RequestEditor, KeyValueEditor, BodyEditor, AuthEditor,
                                    CodeEditor, ResponseView, MethodLabel
    dialogs/                        RenameDialog
```

## Milestones

1. [done] Skeleton: CMake, main window, request tree with folders, request editor, send, raw response, storage
2. [done] All body types, params/headers tables, auth tab, response headers/cookies/status
3. [done] Environments + variables + resolution
4. [done] Pretty view, highlighting, tree view
5. [written] Auto-refresh variables
6. [written] Insomnia import, copy as cURL

## Out of scope

Scripts, tests, websockets, gRPC, GraphQL-specific UI, sync/cloud, OAuth2 flows, code generation.
