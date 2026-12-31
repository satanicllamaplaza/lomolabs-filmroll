# TODO: Check if file is .zip and below 200 MB  
# TODO: Stash uploaded file in a non-executable directory  
# TODO: Ensure filenames are sanitized to prevent path traversal attacks  
# TODO: Limit number of files in ZIP to prevent excessive uploads  
# TODO: Check total extracted size to prevent ZIP bombs  
# TODO: Unzip the file safely  
# TODO: Reject hidden or unexpected file types (.DS_Store, .exe, .sh, etc.)  
# TODO: Check if extracted files are valid JPG or PNG by verifying file headers  
# TODO: Strip EXIF metadata from images to prevent embedded scripts or location leaks  
# TODO: Store extracted files in a non-web-accessible directory  
# TODO: Ensure uploaded files cannot be executed as scripts  
# TODO: Limit upload frequency to prevent abuse (e.g., Flask-Limiter)  
# TODO: Log all uploads (filename, size, user IP, processing results)  
# TODO: Alert on suspicious activity (unusual file sizes, repeated abuse)  
# TODO: Delete all uploaded and processed files after returning results to the user  
# TODO: Ensure deletion happens even if an error occurs (use try/finally or background cleanup)  

