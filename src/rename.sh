# I used this to rename all .py files to .ogpy

for file in src/*.h
do
  mv "$file" "${file%.h}.hpp"
done