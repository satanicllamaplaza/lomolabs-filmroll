import os
import random
import numpy as np
from PIL import Image, ImageFilter
from concurrent.futures import ProcessPoolExecutor, as_completed

# WARN: --------------------- UTILS BELOW ----------------------------

def process_folder(photograph_folder, filter_type, soup_type, blend_strength):
    if filter_type is None:
        print("Invalid filter selection. Exiting.")
        return

    output_folder = os.path.join(photograph_folder, "lomo_lab_prints")
    os.makedirs(output_folder, exist_ok=True)  # Create output folder upfront

    # Get a list of JPG files
    jpg_files = [f for f in os.listdir(photograph_folder) if f.endswith(".jpg")]

    if not jpg_files:
        print("No images to process. Exiting.")
        return

    # Use ProcessPoolExecutor for parallel processing

    with ProcessPoolExecutor() as executor:    #max processing speed full cpu power
    #with ProcessPoolExecutor(max_workers=4) as executor:
        futures = {
            executor.submit(
                process_single_file, filename, photograph_folder, output_folder, filter_type, soup_type, blend_strength
            ): filename
            for filename in jpg_files
        }

        # Track progress and handle results
        for future in as_completed(futures):
            filename = futures[future]
            try:
                if future.result():  # Check if the file was processed successfully
                    print(f"Processed: {filename}")
                else:
                    print(f"Failed to process: {filename}")
            except Exception as e:
                print(f"Error processing {filename}: {e}")

def process_single_file(filename, photograph_folder, output_folder, filter_type, soup_type, blend_strength):
    try:
        photograph_path = os.path.join(photograph_folder, filename)
        photograph = Image.open(photograph_path).convert("RGB")
        new_image = filter_type(photograph, soup_type, blend_strength)
        
        if new_image is not None:
            save_image(new_image, photograph_path, output_folder)
            return True  # Indicate successful processing
    except Exception as e:
        print(f"Error processing {filename}: {e}")
    return False  # Indicate failure

def resize_to_match(img1, img2):
    width, height = img1.size
    return img1, img2.resize((width, height), resample=Image.BILINEAR)

def save_image(img, original_path, output_folder):
    # Construct output path in the output folder with a modified filename
    output_path = os.path.join(output_folder, os.path.basename(original_path).replace(".jpg", "_lomo_labs.jpg"))
    img.save(output_path, "JPEG")
    print(f"New image saved as: {output_path}")

# WARN: --------------------- FILTERS BELOW ----------------------------

def expire_film_filter(img, soup_type=None, blend_strength=None):
    # Load a random wash layer
    wash_folder = "./graphic_stacks/Expired_film_flares/"
    wash_images = [f for f in os.listdir(wash_folder) if f.endswith('.png')]
    if not wash_images:
        print("No wash images found. Returning the original image.")
        return img

    random_wash_path = os.path.join(wash_folder, random.choice(wash_images))
    wash_img = Image.open(random_wash_path).convert("RGBA")  # Keep transparency in wash images

    # Resize wash layer to match photograph dimensions
    wash_img = wash_img.resize(img.size, resample=Image.BILINEAR)

    # Convert images to NumPy arrays
    img_array = np.array(img.convert("RGBA"))
    wash_array = np.array(wash_img)

    # Extract alpha channel from the wash layer
    alpha = wash_array[:, :, 3] / 255.0  # Normalize to 0-1
    blend_intensity = 0.45  # Set blend intensity for the wash layer
    #blend_intensity = 0.15  # Set blend intensity for the wash layer

    # Perform blending operation
    blended_array = img_array[:, :, :3] * (1 - blend_intensity * alpha[:, :, None]) + \
                    wash_array[:, :, :3] * (blend_intensity * alpha[:, :, None])
    blended_array = blended_array.clip(0, 255).astype('uint8')  # Ensure valid pixel range

    # Randomly select two channels to modify
    channels = ['r', 'g', 'b']
    channel_indices = [0, 1, 2]  # Corresponds to r, g, b in NumPy arrays
    random.shuffle(channel_indices)
    channel_1, channel_2, channel_3 = channel_indices

    # Generate random reduce and enhance factors for pixel-level variability
    reduce_factors = np.random.uniform(0.4, 1.0, blended_array.shape[:2])  # Pixel-level reduce factors
    enhance_factors_1 = np.random.uniform(1.0, 1.3, blended_array.shape[:2])  # Pixel-level enhance factors (1)
    enhance_factors_2 = np.random.uniform(1.0, 1.3, blended_array.shape[:2])  # Pixel-level enhance factors (2)

    # Apply pixel-level channel adjustments
    blended_array[:, :, channel_1] = (blended_array[:, :, channel_1] * reduce_factors).clip(0, 255).astype('uint8')
    blended_array[:, :, channel_2] = (blended_array[:, :, channel_2] * enhance_factors_1).clip(0, 255).astype('uint8')
    blended_array[:, :, channel_3] = (blended_array[:, :, channel_3] * enhance_factors_2).clip(0, 255).astype('uint8')

    # Convert back to a PIL image
    final_img = Image.fromarray(blended_array, "RGB")
    return final_img



def film_soup_filter(img1, soup_type, blend_strength):
    """
    Apply the film soup filter to an image.
    
    Parameters:
        img1 (PIL.Image): The original image.
        soup_type (str): The type of soup effect to apply.
        blend_strength (float): Blend strength (0-100).
        darkness_weight (float): Adjusts the effect on dark pixels (higher = less effect on dark pixels).
    
    Returns:
        PIL.Image: The blended image.
    """
    # Load a new random soup image for each photograph
    img2 = load_soup_image(soup_type)
    if img2 is None:
        print("No soup images found. Returning the original image.")
        return img1

    # Resize images to match dimensions
    img1, img2 = resize_to_match(img1, img2)

    # Convert images to NumPy arrays
    img1_array = np.array(img1, dtype=np.float32)  # Shape: (H, W, 3)
    img2_array = np.array(img2, dtype=np.float32)  # Shape: (H, W, 3)

    # Calculate brightness for img1 (normalized to 0-1)
    brightness = np.mean(img1_array, axis=2) / 255.0  # Shape: (H, W)

    # this is used to influence how much darker pixels should be effected by the soup. 
    # this was added to preserve grays more above 3.0 starts to get pretty janky
    darkness_weight=1.25

    # Adjust brightness based on darkness_weight
    adjusted_brightness = brightness ** darkness_weight  # Shape: (H, W)

    # Adjust blend strength based on brightness
    adjusted_dominance = blend_strength * adjusted_brightness  # Shape: (H, W)

    # Add a dimension to adjusted_dominance to match RGB dimensions for broadcasting
    adjusted_dominance = np.expand_dims(adjusted_dominance, axis=2)  # Shape: (H, W, 1)

    # Perform blending
    blended_array = img1_array * (1 - adjusted_dominance) + img2_array * adjusted_dominance

    # Clip values to ensure they stay within the valid range [0, 255]
    blended_array = np.clip(blended_array, 0, 255).astype(np.uint8)

    # Convert the result back to a PIL image
    blended_image = Image.fromarray(blended_array, mode='RGB')

    return blended_image



#def film_soup_filter(img1, soup_type, blend_strength):
#    # Load a new random soup image for each photograph
#    img2 = load_soup_image(soup_type)
#    if img2 is None:
#        print("No soup images found. Returning the original image.")
#        return img1
#
#    # Resize images to match dimensions
#    img1, img2 = resize_to_match(img1, img2)
#
#    # Convert images to NumPy arrays
#    img1_array = np.array(img1, dtype=np.float32)  # Shape: (H, W, 3)
#    img2_array = np.array(img2, dtype=np.float32)  # Shape: (H, W, 3)
#
#    # Calculate brightness for img1 (normalized to 0-1)
#    brightness = np.mean(img1_array, axis=2) / 255.0  # Shape: (H, W)
#
#    # Adjust blend strength based on brightness
#    adjusted_dominance = blend_strength * brightness  # Shape: (H, W)
#
#    # Add a dimension to adjusted_dominance to match RGB dimensions for broadcasting
#    adjusted_dominance = np.expand_dims(adjusted_dominance, axis=2)  # Shape: (H, W, 1)
#
#    # Perform blending
#    blended_array = img1_array * (1 - adjusted_dominance) + img2_array * adjusted_dominance
#
#    # Clip values to ensure they stay within the valid range [0, 255]
#    blended_array = np.clip(blended_array, 0, 255).astype(np.uint8)
#
#    # Convert the result back to a PIL image
#    blended_image = Image.fromarray(blended_array, mode='RGB')
#
#    return blended_image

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

def fade_filter(img1, soup_type=None, fade_strength=0.5):
    # Convert images to NumPy arrays
    img1_array = np.array(img1, dtype=np.float32)  # Shape: (H, W, 3)

    # Convert the RGB image to grayscale and repeat to match RGB channels
    img2_array = np.dot(img1_array[..., :3], [0.299, 0.587, 0.114])[..., None]
    img2_array = np.repeat(img2_array, 3, axis=-1)  # Shape: (H, W, 3)

    # Perform blending
    blended_array = (1 - fade_strength) * img1_array + fade_strength * img2_array

    # Clip values and convert back to uint8
    blended_array = np.clip(blended_array, 0, 255).astype(np.uint8)

    # Convert the result back to a PIL image
    return Image.fromarray(blended_array, mode="RGB")

def flip_brownie(img, soup_type=None, blur_radius=10):
    """
    Apply the flipped Brownie Hawkeye effect:
    - The center region remains sharp.
    - The edges progressively blur.
    
    Parameters:
        img (PIL.Image): Input image.
        blur_radius (int): Radius for the Gaussian blur (controls blurriness).
        
    Returns:
        PIL.Image: Image with the effect applied.
    """
    # Convert the image to a NumPy array
    img_array = np.array(img, dtype=np.float32)  # Shape: (H, W, 3)

    # Create a blurred version of the image
    blurred_img = img.filter(ImageFilter.GaussianBlur(blur_radius))
    blurred_array = np.array(blurred_img, dtype=np.float32)

    # Get image dimensions
    height, width = img_array.shape[:2]

    # Calculate the normalized distance map from the center
    y, x = np.ogrid[:height, :width]
    center_y, center_x = height / 2, width / 2
    distance_map = np.sqrt((x - center_x)**2 + (y - center_y)**2)
    max_distance = np.sqrt(center_x**2 + center_y**2)
    distance_map /= max_distance  # Normalize to range [0, 1]

    # Define a sharpness mask where the central 1/9th is fully sharp
    center_radius_y, center_radius_x = height / 6, width / 6
    sharp_area = (
        (np.abs(y - center_y) <= center_radius_y) &
        (np.abs(x - center_x) <= center_radius_x)
    )
    sharp_mask = 1 - distance_map  # Invert distance map for blending
    sharp_mask[sharp_area] = 1.0  # Full focus for the center 1/9th

    # Ensure sharpness mask is 3D to match image dimensions
    sharp_mask = sharp_mask[..., np.newaxis]

    # Blend the images
    blended_array = img_array * sharp_mask + blurred_array * (1 - sharp_mask)

    # Clip and convert back to uint8
    blended_array = np.clip(blended_array, 0, 255).astype(np.uint8)

    # Convert the result back to a PIL image
    return Image.fromarray(blended_array)


# WARN: --------------------- UI / MAIN BELOW ----------------------------

def main():
    photograph_folder = input("Enter the path to your folder of photographs (JPG): ")
    if not photograph_folder.strip():
        print("Error: Photograph folder path is empty.")
        return

    filter_selection = input("Select a filter: \n 1, Expired Film \n 2, Film Soup \n 3, b&w Fade \n 4, flip the brownie \n").strip()

    # Default values
    filter_type = None
    soup_type = None
    blend_strength = None

    if filter_selection == "1":
        filter_type = expire_film_filter
    elif filter_selection == "2":
        filter_type = film_soup_filter
        # Get the type of soup
        soups = ["beer", "gin", "rose", "rum", "whiskey"]
        soup_type = input(f"Choose a soup ({', '.join(soups)}): ").strip().lower()
        if soup_type not in soups:
            print("Invalid soup type. Exiting.")
            return

        # Get blend strength
        blend_strength_input = input("How much should the film soak up? (0-100): ").strip()
        if not blend_strength_input:
            print("No blend strength entered. Defaulting to 100.")
            blend_strength = 1.0  # Default to maximum blend
        else:
            try:
                blend_strength = int(blend_strength_input) / 100
            except ValueError:
                print("Invalid blend strength. Exiting.")
                return
    
    elif filter_selection == "3":
        filter_type = fade_filter
        # Get blend strength
        blend_strength_input = input("How much should the film fade? (0-100): ").strip()
        if not blend_strength_input:
            print("No blend strength entered. Defaulting to 100.")
            blend_strength = 1.0  # Default to maximum blend
        else:
            try:
                blend_strength = int(blend_strength_input) / 100
            except ValueError:
                print("Invalid blend strength. Exiting.")
                return

    elif filter_selection == "4":
        filter_type = flip_brownie
        blend_strength_input = input("Effect type, 1-25 blurs edges, 30-100 fades edges: ").strip()
        if not blend_strength_input:
            print("No blur radius entered. Defaulting to 10.")
            blend_strength = 10
        else:
            try:
                blend_strength = int(blend_strength_input)
            except ValueError:
                print("Invalid blur radius. Exiting.")
                return
    
    else:
        print("Invalid filter selection. Exiting.")
        return

    # Process the folder with the selected filter
    process_folder(photograph_folder, filter_type, soup_type, blend_strength)


if __name__ == "__main__":
    main()

