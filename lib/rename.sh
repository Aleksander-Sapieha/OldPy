for file in lib/*.py
do
  mv "$file" "${file%.py}.ogpy"
done