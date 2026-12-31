import os
import random
from PIL import Image

def get_user_inputs():
    # Get the folder of photographs to process
    photograph_folder = input("Enter the path to the folder containing your photographs (JPG): ")

    # Get the type of soup
    soups = ["beer", "gin", "rose", "rum", "whiskey"]
    soup_type = input(f"Choose a soup ({', '.join(soups)}): ").strip().lower()
    if soup_type not in soups:
        print("Invalid soup type. Exiting.")
        return None, None, None

    # Get blend strength
    blend_strength_input = input("How much should the film soak up? (0-100): ").strip()

    # Check if the input is empty and set to 100 if it is
    if not blend_strength_input:
        print("Oops! You forgot to set a soak time... looks like your film soaked too long! Setting blend strength to 100.")
        blend_strength = 100
    else:
        try:
            blend_strength = int(blend_strength_input)
            blend_strength = max(0, min(100, blend_strength))  # Clamp between 0 and 100
        except ValueError:
            print("Invalid input. Please enter a number between 0 and 100.")
            return None, None, None

    return photograph_folder, soup_type, blend_strength / 100  # Normalize to 0-1 range

def load_soup_image(soup_type):
    # Randomly select a soup image from the chosen folder
    soup_folder = os.path.join("graphic_stacks/film_soups", soup_type)
    soup_images = [f for f in os.listdir(soup_folder) if f.endswith('.png')]
    if not soup_images:
        print(f"No images found in the '{soup_type}' folder.")
        return None

    random_soup_path = os.path.join(soup_folder, random.choice(soup_images))
    soup_image = Image.open(random_soup_path).convert("RGB")
    return soup_image

def resize_to_match(img1, img2):
    width, height = img1.size
    return img1, img2.resize((width, height), resample=Image.BILINEAR)

def blend_images(img1, img2, user_dominance_factor):
    # Resize both images to match dimensions
    img1, img2 = resize_to_match(img1, img2)

    # Blend each pixel based on user_dominance_factor and pixel brightness
    blended_img = Image.new('RGB', img1.size)
    for x in range(img1.width):
        for y in range(img1.height):
            r1, g1, b1 = img1.getpixel((x, y))
            r2, g2, b2 = img2.getpixel((x, y))

            # Calculate brightness of the original pixel (img1)
            brightness = (r1 + g1 + b1) / 3 / 255  # Normalize to 0-1

            # Calculate adjusted dominance factor based on brightness
            adjusted_dominance = user_dominance_factor * brightness

            # Blend colors using the adjusted dominance factor
            r = int(r1 * (1 - adjusted_dominance) + r2 * adjusted_dominance)
            g = int(g1 * (1 - adjusted_dominance) + g2 * adjusted_dominance)
            b = int(b1 * (1 - adjusted_dominance) + b2 * adjusted_dominance)

            blended_img.putpixel((x, y), (r, g, b))

    return blended_img

#def blend_images(img1, img2, user_dominance_factor):
#    # Resize both images to match dimensions
#    img1, img2 = resize_to_match(img1, img2)
#
#    # Blend each pixel based on user_dominance_factor and pixel brightness
#    blended_img = Image.new('RGB', img1.size)
#    for x in range(img1.width):
#        for y in range(img1.height):
#            r1, g1, b1 = img1.getpixel((x, y))
#            r2, g2, b2 = img2.getpixel((x, y))
#
#            # Calculate brightness of the original pixel (img1)
#            brightness = (r1 + g1 + b1) / 3 / 255  # Normalize to 0-1
#
#            # Adjust the dominance factor based on brightness
#            if brightness < 0.33:
#                # Restrict influence more for dark pixels
#                adjusted_dominance = user_dominance_factor * 0.85  # Decrease dominance
#            elif brightness > 0.66:
#                # Encourage influence more for light pixels
#                adjusted_dominance = user_dominance_factor * 1.15  # Increase dominance
#            else:
#                # For pixels in the middle, keep the original adjustment
#                adjusted_dominance = user_dominance_factor
#
#            # Ensure dominance factor doesn't exceed 1
#            adjusted_dominance = min(adjusted_dominance, 1)
#
#            # Blend colors using the adjusted dominance factor
#            r = int(r1 * (1 - adjusted_dominance) + r2 * adjusted_dominance)
#            g = int(g1 * (1 - adjusted_dominance) + g2 * adjusted_dominance)
#            b = int(b1 * (1 - adjusted_dominance) + b2 * adjusted_dominance)
#
#            blended_img.putpixel((x, y), (r, g, b))
#
#    return blended_img

def save_image(img, original_path, output_folder):
    # Construct output path in the output folder with a modified filename
    output_path = os.path.join(output_folder, os.path.basename(original_path).replace(".jpg", "_filmsoup.jpg"))
    img.save(output_path, "JPEG")
    print(f"Film soup image saved as: {output_path}")

def process_folder(photograph_folder, soup_type, dominance_factor):
    output_folder = os.path.join(photograph_folder, "film_soup_results")
    os.makedirs(output_folder, exist_ok=True)

    # Process each JPG file in the folder
    for filename in os.listdir(photograph_folder):
        if filename.endswith(".jpg"):
            photograph_path = os.path.join(photograph_folder, filename)
            try:
                # Load the photograph
                photograph = Image.open(photograph_path).convert("RGB")
                
                # Load a new random soup image for each photograph
                soup_image = load_soup_image(soup_type)
                if soup_image is None:
                    print(f"Skipping {filename}: No soup images found in {soup_type} folder.")
                    continue

                # Apply the blend
                blended_img = blend_images(photograph, soup_image, dominance_factor)
                
                # Save the result
                save_image(blended_img, photograph_path, output_folder)
            except IOError:
                print(f"Error: Could not open {photograph_path}.")

def main():
    photograph_folder, soup_type, dominance_factor = get_user_inputs()
    if not photograph_folder or not soup_type:
        return

    # Apply film soup effect to all images in the folder
    process_folder(photograph_folder, soup_type, dominance_factor)

if __name__ == "__main__":
    main()

