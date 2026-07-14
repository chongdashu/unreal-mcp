"""
Blueprint Node Tools for Unreal MCP.

This module provides tools for manipulating Blueprint graph nodes and connections.
"""

import logging
from typing import Dict, List, Any, Optional
from mcp.server.fastmcp import FastMCP, Context

# Get logger
logger = logging.getLogger("UnrealMCP")

def _send(command: str, params: Dict[str, Any]) -> Dict[str, Any]:
    """Send a command to Unreal and normalize the error paths."""
    from unreal_mcp_server import get_unreal_connection

    try:
        unreal = get_unreal_connection()
        if not unreal:
            logger.error("Failed to connect to Unreal Engine")
            return {"success": False, "message": "Failed to connect to Unreal Engine"}

        logger.info(f"{command} params: {params}")
        response = unreal.send_command(command, params)

        if not response:
            logger.error("No response from Unreal Engine")
            return {"success": False, "message": "No response from Unreal Engine"}

        logger.info(f"{command} response: {response}")
        return response
    except Exception as e:
        error_msg = f"Error running {command}: {e}"
        logger.error(error_msg)
        return {"success": False, "message": error_msg}

def register_blueprint_node_tools(mcp: FastMCP):
    """Register Blueprint node manipulation tools with the MCP server."""
    
    @mcp.tool()
    def add_blueprint_event_node(
        ctx: Context,
        blueprint_name: str,
        event_name: str,
        node_position = None
    ) -> Dict[str, Any]:
        """
        Add an event node to a Blueprint's event graph.
        
        Args:
            blueprint_name: Name of the target Blueprint
            event_name: Name of the event. Use 'Receive' prefix for standard events:
                       - 'ReceiveBeginPlay' for Begin Play
                       - 'ReceiveTick' for Tick
                       - etc.
            node_position: Optional [X, Y] position in the graph
            
        Returns:
            Response containing the node ID and success status
        """
        from unreal_mcp_server import get_unreal_connection
        
        try:
            # Handle default value within the method body
            if node_position is None:
                node_position = [0, 0]
            
            params = {
                "blueprint_name": blueprint_name,
                "event_name": event_name,
                "node_position": node_position
            }
            
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            
            logger.info(f"Adding event node '{event_name}' to blueprint '{blueprint_name}'")
            response = unreal.send_command("add_blueprint_event_node", params)
            
            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}
            
            logger.info(f"Event node creation response: {response}")
            return response
            
        except Exception as e:
            error_msg = f"Error adding event node: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}
    
    @mcp.tool()
    def add_blueprint_input_action_node(
        ctx: Context,
        blueprint_name: str,
        action_name: str,
        node_position = None
    ) -> Dict[str, Any]:
        """
        Add an input action event node to a Blueprint's event graph.
        
        Args:
            blueprint_name: Name of the target Blueprint
            action_name: Name of the input action to respond to
            node_position: Optional [X, Y] position in the graph
            
        Returns:
            Response containing the node ID and success status
        """
        from unreal_mcp_server import get_unreal_connection
        
        try:
            # Handle default value within the method body
            if node_position is None:
                node_position = [0, 0]
            
            params = {
                "blueprint_name": blueprint_name,
                "action_name": action_name,
                "node_position": node_position
            }
            
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            
            logger.info(f"Adding input action node for '{action_name}' to blueprint '{blueprint_name}'")
            response = unreal.send_command("add_blueprint_input_action_node", params)
            
            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}
            
            logger.info(f"Input action node creation response: {response}")
            return response
            
        except Exception as e:
            error_msg = f"Error adding input action node: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}
    
    @mcp.tool()
    def add_blueprint_function_node(
        ctx: Context,
        blueprint_name: str,
        target: str,
        function_name: str,
        params = None,
        node_position = None,
        graph_name: str = ""
    ) -> Dict[str, Any]:
        """
        Add a function call node to a Blueprint graph.

        Args:
            blueprint_name: Name of the target Blueprint
            target: Class owning the function - accepts names (GameplayStatics,
                    KismetMathLibrary), /Script paths, or /Game blueprint paths.
                    Empty means the blueprint's own class.
            function_name: Name of the function to call
            params: Optional pin defaults, e.g. {"Duration": 2.0, "ActorClass": "PointLight"}
            node_position: Optional [X, Y] position in the graph
            graph_name: Graph to add to (default: the event graph)

        Returns:
            Response containing the node ID and success status
        """
        from unreal_mcp_server import get_unreal_connection
        
        try:
            # Handle default values within the method body
            if params is None:
                params = {}
            if node_position is None:
                node_position = [0, 0]
            
            command_params = {
                "blueprint_name": blueprint_name,
                "target": target,
                "function_name": function_name,
                "params": params,
                "node_position": node_position,
                "graph_name": graph_name
            }
            
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            
            logger.info(f"Adding function node '{function_name}' to blueprint '{blueprint_name}'")
            response = unreal.send_command("add_blueprint_function_node", command_params)
            
            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}
            
            logger.info(f"Function node creation response: {response}")
            return response
            
        except Exception as e:
            error_msg = f"Error adding function node: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}
            
    @mcp.tool()
    def connect_blueprint_nodes(
        ctx: Context,
        blueprint_name: str,
        source_node_id: str,
        source_pin: str,
        target_node_id: str,
        target_pin: str,
        graph_name: str = ""
    ) -> Dict[str, Any]:
        """
        Connect two nodes in a Blueprint graph (schema-validated).

        Args:
            blueprint_name: Name of the target Blueprint
            source_node_id: ID of the source node
            source_pin: Name of the output pin on the source node
            target_node_id: ID of the target node
            target_pin: Name of the input pin on the target node
            graph_name: Graph containing the nodes (default: the event graph)

        Returns:
            Response indicating success or failure
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            params = {
                "blueprint_name": blueprint_name,
                "source_node_id": source_node_id,
                "source_pin": source_pin,
                "target_node_id": target_node_id,
                "target_pin": target_pin,
                "graph_name": graph_name
            }
            
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            
            logger.info(f"Connecting nodes in blueprint '{blueprint_name}'")
            response = unreal.send_command("connect_blueprint_nodes", params)
            
            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}
            
            logger.info(f"Node connection response: {response}")
            return response
            
        except Exception as e:
            error_msg = f"Error connecting nodes: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}
    
    @mcp.tool()
    def add_blueprint_variable(
        ctx: Context,
        blueprint_name: str,
        variable_name: str,
        variable_type: str,
        is_exposed: bool = False,
        default_value: str = "",
        category: str = ""
    ) -> Dict[str, Any]:
        """
        Add a variable of any type to a Blueprint.

        Args:
            blueprint_name: Name of the target Blueprint
            variable_name: Name of the variable
            variable_type: Boolean, Byte, Integer, Integer64, Float, Name, String, Text,
                           Vector, Vector2D, Rotator, Transform, Color, LinearColor,
                           any struct/enum name, "Object:<class>", "Class:<class>",
                           "SoftObject:<class>", or arrays via "Array<...>" / "Float[]"
            is_exposed: Whether the variable is instance-editable
            default_value: Optional default value literal
            category: Optional editor category for organization

        Returns:
            Response indicating success or failure
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            params = {
                "blueprint_name": blueprint_name,
                "variable_name": variable_name,
                "variable_type": variable_type,
                "is_exposed": is_exposed,
                "default_value": default_value,
                "category": category
            }
            
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            
            logger.info(f"Adding variable '{variable_name}' to blueprint '{blueprint_name}'")
            response = unreal.send_command("add_blueprint_variable", params)
            
            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}
            
            logger.info(f"Variable creation response: {response}")
            return response
            
        except Exception as e:
            error_msg = f"Error adding variable: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}
    
    @mcp.tool()
    def add_blueprint_get_self_component_reference(
        ctx: Context,
        blueprint_name: str,
        component_name: str,
        node_position = None
    ) -> Dict[str, Any]:
        """
        Add a node that gets a reference to a component owned by the current Blueprint.
        This creates a node similar to what you get when dragging a component from the Components panel.
        
        Args:
            blueprint_name: Name of the target Blueprint
            component_name: Name of the component to get a reference to
            node_position: Optional [X, Y] position in the graph
            
        Returns:
            Response containing the node ID and success status
        """
        from unreal_mcp_server import get_unreal_connection
        
        try:
            # Handle None case explicitly in the function
            if node_position is None:
                node_position = [0, 0]
            
            params = {
                "blueprint_name": blueprint_name,
                "component_name": component_name,
                "node_position": node_position
            }
            
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            
            logger.info(f"Adding self component reference node for '{component_name}' to blueprint '{blueprint_name}'")
            response = unreal.send_command("add_blueprint_get_self_component_reference", params)
            
            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}
            
            logger.info(f"Self component reference node creation response: {response}")
            return response
            
        except Exception as e:
            error_msg = f"Error adding self component reference node: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}
    
    @mcp.tool()
    def add_blueprint_self_reference(
        ctx: Context,
        blueprint_name: str,
        node_position = None
    ) -> Dict[str, Any]:
        """
        Add a 'Get Self' node to a Blueprint's event graph that returns a reference to this actor.
        
        Args:
            blueprint_name: Name of the target Blueprint
            node_position: Optional [X, Y] position in the graph
            
        Returns:
            Response containing the node ID and success status
        """
        from unreal_mcp_server import get_unreal_connection
        
        try:
            if node_position is None:
                node_position = [0, 0]
                
            params = {
                "blueprint_name": blueprint_name,
                "node_position": node_position
            }
            
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            
            logger.info(f"Adding self reference node to blueprint '{blueprint_name}'")
            response = unreal.send_command("add_blueprint_self_reference", params)
            
            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}
            
            logger.info(f"Self reference node creation response: {response}")
            return response
            
        except Exception as e:
            error_msg = f"Error adding self reference node: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}
    
    @mcp.tool()
    def find_blueprint_nodes(
        ctx: Context,
        blueprint_name: str,
        node_type: str = "",
        event_name: str = "",
        graph_name: str = ""
    ) -> Dict[str, Any]:
        """
        Find nodes in any graph of a Blueprint. With no filters, lists every node.

        Args:
            blueprint_name: Name or path of the target Blueprint
            node_type: Optional filter - "Event", or a node class like "CallFunction",
                       "IfThenElse", "VariableSet" (K2Node_ prefix optional)
            event_name: With node_type "Event", the exact event (e.g. ReceiveBeginPlay)
            graph_name: Graph to search (default: the event graph)

        Returns:
            node_guids plus a nodes array with id, class, title and position
        """
        return _send("find_blueprint_nodes", {
            "blueprint_name": blueprint_name,
            "node_type": node_type,
            "event_name": event_name,
            "graph_name": graph_name
        })

    @mcp.tool()
    def get_blueprint_graph(
        ctx: Context,
        blueprint_name: str,
        graph_name: str = ""
    ) -> Dict[str, Any]:
        """
        Read a full blueprint graph: every node with its pins, default values and
        connections. Works on event graphs, function graphs and macros of any
        blueprint type (actor, widget, anim, level blueprint...).

        Args:
            blueprint_name: Name or path of the target Blueprint ("LevelBlueprint" works too)
            graph_name: Graph to read (default: the event graph). Use get_blueprint_info
                        to list available graphs.

        Returns:
            Graph structure with nodes, pins and connections
        """
        return _send("get_blueprint_graph", {
            "blueprint_name": blueprint_name,
            "graph_name": graph_name
        })

    @mcp.tool()
    def get_node_details(
        ctx: Context,
        blueprint_name: str,
        node_id: str,
        graph_name: str = ""
    ) -> Dict[str, Any]:
        """
        Inspect a single node: class, title, position and all pins with their
        types, defaults and connections.

        Args:
            blueprint_name: Name or path of the target Blueprint
            node_id: GUID of the node
            graph_name: Optional graph to restrict the search to (all graphs otherwise)
        """
        return _send("get_node_details", {
            "blueprint_name": blueprint_name,
            "node_id": node_id,
            "graph_name": graph_name
        })

    @mcp.tool()
    def add_blueprint_node(
        ctx: Context,
        blueprint_name: str,
        node_type: str,
        graph_name: str = "",
        node_position: List[float] = None,
        event_name: str = "",
        target_class: str = "",
        variable_name: str = ""
    ) -> Dict[str, Any]:
        """
        Add any kind of node to any blueprint graph.

        Args:
            blueprint_name: Name or path of the target Blueprint
            node_type: One of Branch, Sequence, Cast, CustomEvent, VariableGet,
                       VariableSet, Self, Reroute, SpawnActor - or any K2Node class
                       name (e.g. "K2Node_MakeArray", "Select")
            graph_name: Graph to add to (default: the event graph)
            node_position: Optional [X, Y] position
            event_name: Required for CustomEvent
            target_class: Required for Cast; optional class default for SpawnActor
            variable_name: Required for VariableGet/VariableSet

        Returns:
            The created node with its ID and pins (use the pins to wire connections)
        """
        params = {
            "blueprint_name": blueprint_name,
            "node_type": node_type,
            "graph_name": graph_name,
            "node_position": node_position or [0, 0]
        }
        if event_name:
            params["event_name"] = event_name
        if target_class:
            params["target_class"] = target_class
        if variable_name:
            params["variable_name"] = variable_name
        return _send("add_blueprint_node", params)

    @mcp.tool()
    def delete_blueprint_node(
        ctx: Context,
        blueprint_name: str,
        node_id: str,
        graph_name: str = ""
    ) -> Dict[str, Any]:
        """
        Delete a node from a blueprint graph (its connections are broken safely).

        Args:
            blueprint_name: Name or path of the target Blueprint
            node_id: GUID of the node to delete
            graph_name: Optional graph to restrict the search to
        """
        return _send("delete_blueprint_node", {
            "blueprint_name": blueprint_name,
            "node_id": node_id,
            "graph_name": graph_name
        })

    @mcp.tool()
    def set_pin_default_value(
        ctx: Context,
        blueprint_name: str,
        node_id: str,
        pin_name: str,
        value,
        graph_name: str = ""
    ) -> Dict[str, Any]:
        """
        Set the default value of an input pin on any node.

        Args:
            blueprint_name: Name or path of the target Blueprint
            node_id: GUID of the node
            pin_name: Name of the input pin
            value: Bool/number/string, [X,Y,Z] for vectors/rotators, class name or
                   asset path for class/object pins
            graph_name: Optional graph hint
        """
        return _send("set_pin_default_value", {
            "blueprint_name": blueprint_name,
            "node_id": node_id,
            "pin_name": pin_name,
            "value": value,
            "graph_name": graph_name
        })

    @mcp.tool()
    def disconnect_blueprint_nodes(
        ctx: Context,
        blueprint_name: str,
        node_id: str,
        pin_name: str,
        target_node_id: str = "",
        target_pin: str = "",
        graph_name: str = ""
    ) -> Dict[str, Any]:
        """
        Break pin connections. With only node_id+pin_name, breaks all links on that
        pin; pass target_node_id (and optionally target_pin) to break one link.
        """
        return _send("disconnect_blueprint_nodes", {
            "blueprint_name": blueprint_name,
            "node_id": node_id,
            "pin_name": pin_name,
            "target_node_id": target_node_id,
            "target_pin": target_pin,
            "graph_name": graph_name
        })

    @mcp.tool()
    def set_node_position(
        ctx: Context,
        blueprint_name: str,
        node_id: str,
        node_position: List[float],
        graph_name: str = ""
    ) -> Dict[str, Any]:
        """Move a node to a new [X, Y] position in its graph."""
        return _send("set_node_position", {
            "blueprint_name": blueprint_name,
            "node_id": node_id,
            "node_position": node_position,
            "graph_name": graph_name
        })

    logger.info("Blueprint node tools registered successfully")