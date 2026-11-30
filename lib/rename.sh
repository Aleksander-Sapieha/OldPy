# I used this to rename all .py files to .ogpy

for file in lib/*.py
do
  mv "$file" "${file%.py}.ogpy"
done