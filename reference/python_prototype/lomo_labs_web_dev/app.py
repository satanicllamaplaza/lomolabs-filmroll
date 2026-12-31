from flask import Flask, request, jsonify
from flask_cors import CORS  # Import CORS
import os
from werkzeug.utils import secure_filename

app = Flask(__name__)

# Allow CORS only for your frontend URL (adjust if your frontend is hosted elsewhere)
CORS(app, origins=["http://localhost:3000", "https://satanicllamaplaza.com/"])

UPLOAD_FOLDER = 'uploads'
os.makedirs(UPLOAD_FOLDER, exist_ok=True)

app.config['UPLOAD_FOLDER'] = UPLOAD_FOLDER

@app.route('/upload', methods=['POST'])
def upload_files():
    if 'images' not in request.files:
        return jsonify({"error": "No images found"}), 400

    files = request.files.getlist('images')
    filter_data = request.form.get('filterData')

    if not filter_data:
        return jsonify({"error": "No filter data received"}), 400

    saved_files = []
    for file in files:
        filename = secure_filename(file.filename)
        filepath = os.path.join(app.config['UPLOAD_FOLDER'], filename)
        file.save(filepath)
        saved_files.append(filepath)

    # Save filter data as JSON
    with open(os.path.join(UPLOAD_FOLDER, 'filterRecipe.json'), 'w') as f:
        f.write(filter_data)

    return jsonify({"message": "Files uploaded successfully!", "saved_files": saved_files})

if __name__ == '__main__':
    app.run(host='0.0.0.0', port=5000)

