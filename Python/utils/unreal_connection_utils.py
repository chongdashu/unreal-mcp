"""
Utilities for working with Unreal Engine connections.

This module provides helper functions for common operations with Unreal Engine connections.
Enhanced with better Chinese character support and error handling.
"""

import logging
import json
from typing import Dict, List, Any

# Get logger
logger = logging.getLogger("UnrealMCP")

def format_chinese_friendly_log(message: str, data: Any = None) -> str:
    """Format log message with Chinese-friendly encoding."""
    if data is not None:
        if isinstance(data, (dict, list)):
            data_str = json.dumps(data, ensure_ascii=False, indent=2)
        else:
            data_str = str(data)
        return f"{message}: {data_str}"
    return message

def get_unreal_engine_connection():
    """Get a connection to Unreal Engine."""
    from unreal_mcp_server import get_unreal_connection
    
    unreal = get_unreal_connection()
    if not unreal:
        logger.error("Failed to connect to Unreal Engine")
    
    return unreal

def send_unreal_command(command_name: str, params: Dict[str, Any]) -> Dict[str, Any]:
    """Send a command to Unreal Engine with proper error handling and Chinese character support."""
    try:
        unreal = get_unreal_engine_connection()
        if not unreal:
            return {"success": False, "message": "Unable to connect to Unreal Engine"}

        # Use Chinese-friendly logging
        logger.info(format_chinese_friendly_log(f"Sending command '{command_name}' with parameters", params))
        response = unreal.send_command(command_name, params)

        if not response:
            logger.error(f"Command '{command_name}' received no response from Unreal Engine")
            return {"success": False, "message": "No response received from Unreal Engine"}

        # Log response, ensuring Chinese characters display correctly
        logger.info(format_chinese_friendly_log(f"Command '{command_name}' response", response))
        return response

    except Exception as e:
        error_msg = f"Error executing Unreal command '{command_name}': {e}"
        logger.error(error_msg)
        return {"success": False, "message": error_msg}

def validate_chinese_text(text: str) -> bool:
    """Validate that Chinese text can be properly encoded and decoded."""
    try:
        # Test encoding and decoding
        encoded = text.encode('utf-8')
        decoded = encoded.decode('utf-8')
        return decoded == text
    except (UnicodeEncodeError, UnicodeDecodeError):
        return False

def sanitize_chinese_params(params: Dict[str, Any]) -> Dict[str, Any]:
    """Sanitize parameters to ensure Chinese characters are properly handled."""
    def sanitize_value(value):
        if isinstance(value, str):
            # Ensure the string can be properly encoded
            if not validate_chinese_text(value):
                logger.warning(f"Detected potentially problematic Chinese characters: {repr(value)}")
                # Try to fix common encoding issues
                try:
                    # Handle common encoding issues
                    fixed = value.encode('utf-8', errors='ignore').decode('utf-8')
                    return fixed
                except:
                    return value
            return value
        elif isinstance(value, dict):
            return {k: sanitize_value(v) for k, v in value.items()}
        elif isinstance(value, list):
            return [sanitize_value(item) for item in value]
        else:
            return value

    return sanitize_value(params)