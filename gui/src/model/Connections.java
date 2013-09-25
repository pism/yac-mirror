package model;

import java.util.ArrayList;
import java.util.List;

import util.Align;

public class Connections {
	
	private List<Connection> connections;

	public Connections() {
		connections = new ArrayList<Connection>();
	}
	
	public boolean isEmpty() {
		return connections.isEmpty();
	}
	
	public int size() {
		return connections.size();
	}
	
	/**
	 * Adds given Connection to connections. Takes care of merging, in case a 
	 * connection with the same source align and source index already exists.
	 * 
	 * @param connection to be added
	 */
	public void addConnection(Connection connection) {
		Connection existing = getBySource(connection.getSourceAlign(), 
				connection.getSourceIndex());
		if (existing == null) {
			connections.add(connection);
		} else {
			List<Integer> connectionTargets = connection.getTargetIndices();
			List<Integer> targets = new ArrayList<Integer>(existing
					.getTargetIndices());
			if (!targets.contains(connection.getTargetIndices())) {
				targets.addAll(connectionTargets);
			}
			Connection toBeAdded = new Connection(connection.getSourceAlign(), 
					connection.getSourceIndex(), targets);
			connections.remove(existing);
			connections.add(toBeAdded);
		}
	}
	
	/**
	 * Creates and adds a new Connection. If a connection with given sourceAlign 
	 * and sourceIndex already exists, the targetIndex is added to its 
	 * targetIndices list.
	 * 
	 * @param sourceAlign	side of source (LEFT or RIGHT)
	 * @param sourceIndex	index of source
	 * @param targetIndex	index of target
	 */
	public void addConnection(Align sourceAlign, int sourceIndex, 
			int targetIndex) {
		Connection connection = getBySource(sourceAlign, sourceIndex);
		if (connection == null) {
			connection = new Connection(sourceAlign, sourceIndex, targetIndex);
			connections.add(connection);
		} else {
			List<Integer> targetIndices = connection.getTargetIndices();
			if (!targetIndices.contains(targetIndex)) {
				targetIndices.add(targetIndex);
			}
			connections.remove(connection);
			connection = new Connection(sourceAlign, sourceIndex, 
					targetIndices);
			connections.add(connection);
		}
	}
	
	/**
	 * Removes Connection at given align and given index.
	 * 
	 * @param align side where to remove (LEFT or RIGHT)
	 * @param index	index where to remove
	 */
	public void removeConnection(Align align, int index) {
		// break: assumes that there is only 1 connection with these parameters
		for (Connection connection : connections) {
			if (connection.getSourceAlign() == align
					&& connection.containsAsSource(index)) {
				connections.remove(connection);
				break;
			} else if (connection.getTargetAlign() == align
					&& connection.containsAsTarget(index)) {
				connections.remove(connection);
				break;
			}
		}
	}

	/**
	 * Checks if there is a connection with source at align and index.
	 *  
	 * @param sourceAlign	side of source (LEFT or RIGHT)
	 * @param sourceIndex	index of source
	 * @return true if connection exists
	 */
	public boolean containsSource(Align sourceAlign, int sourceIndex) {
		for (Connection connection : connections) {
			if (!connection.getSourceAlign().equals(sourceAlign))
				continue;
			if (connection.containsAsSource(sourceIndex))
				return true;
		}
		return false;
	}
	
	/**
	 * Returns the Connection that has the specified align and index values 
	 * either at source or at target.
	 * 
	 * @param align	side (LEFT or RIGHT) of source or target
	 * @param index	index of source or target
	 * @return connection with given attributes
	 */
	public Connection get(Align align, int index) {
		Connection connected = null;
		for (Connection connection : connections) {
			if (connection.getSourceAlign() == align
					&& connection.containsAsSource(index)) {
				return connection;
			} else if (connection.getTargetAlign() == align
					&& connection.containsAsTarget(index)) {
				return connection;
			}
		}
		return connected;
	}
	
	/**
	 * Returns the Connection that has the specified sourceAlign and 
	 * sourceIndex values.
	 *   
	 * @param sourceAlign	side of source (LEFT or RIGHT)
	 * @param sourceIndex	index of source
	 * @return connection with given attributes, or null if it does not exist
	 */
	public Connection getBySource(Align sourceAlign, int sourceIndex) {
		Connection toReturn = null;
		for (Connection connection : connections) {
			if (!connection.getSourceAlign().equals(sourceAlign))
				continue;
			if (connection.containsAsSource(sourceIndex))
				toReturn = connection;
		}
		return toReturn;
	}
	
	/**
	 * Checks if Connection exists that is either source or target at given 
	 * align and given index.
	 * 
	 * @param align	side (LEFT or RIGHT) of source or target
	 * @param index index of source or target
	 * @return true if connection exists
	 */
	public boolean connectionExists(Align align, int index) {
		for (Connection connection : connections) {
			if (connection.getSourceAlign() == align
					&& connection.containsAsSource(index)) {
				return true;
			} else if (connection.getTargetAlign() == align
					&& connection.containsAsTarget(index)) {
				return true;
			}
		}
		return false;
	}
	
	/**
	 * Checks if a connection at given align and given index is a source.
	 * 
	 * @param align	which side (LEFT or RIGHT)
	 * @param index	index of connection
	 * @return true if connection is source, false if it is target, or if no 
	 * connection exists
	 */
	public boolean isSource(Align align, int index) {
		if (!connectionExists(align, index)) {
			return false;
		}
		for (Connection connection : connections) {
			if (connection.getSourceAlign() == align
					&& connection.containsAsSource(index)) {
				return true;
			}
		}
		return false;
	}
	
	/**
	 * @return list of connections
	 */
	public List<Connection> getConnections() {
		return connections;
	}
}