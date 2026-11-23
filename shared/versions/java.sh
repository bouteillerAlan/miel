if [ -f pom.xml ] || [ -f build.gradle ] || [ -f build.gradle.kts ]; then
  java_output=$(java -version 2>&1) || java_output=nover
  java_output=$(printf '%s\n' "$java_output" | awk -F '"' '/version/ { print $2; exit }')
  add '' "${java_output:-nover}"
fi
