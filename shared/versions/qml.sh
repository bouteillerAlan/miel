qml_project=
for qml_file in .qmlproject ./*.qmlproject ./*.qml; do
  if [ -f "$qml_file" ]; then
    qml_project=1
    break
  fi
done
if [ -n "$qml_project" ]; then
  qml_output=nover
  if command -v qml >/dev/null 2>&1; then
    qml_output=$(qml --version 2>&1 | awk 'NR == 1 { print $NF; exit }')
  elif command -v qmake >/dev/null 2>&1; then
    qml_output=$(version qmake -query QT_VERSION)
  fi
  add 'QML' "${qml_output:-nover}"
fi
