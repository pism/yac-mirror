package model;

import java.util.ArrayList;
import java.util.List;

import util.Align;

public class Connections {
	
	private List<Connection> connections;

	public Connections() {
		connections = new ArrayList<Connection>();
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
		Connection connection = get(sourceAlign, sourceIndex);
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
	 * Returns the Connection that has the specified sourceAlign and 
	 * sourceIndex values.
	 *   
	 * @param sourceAlign	side of source (LEFT or RIGHT)
	 * @param sourceIndex	index of source
	 * @return connection with given attributes, or null if it does not exist
	 */
	public Connection get(Align sourceAlign, int sourceIndex) {
		Connection toReturn = null;
		for (Connection connection : connections) {
			if (!connection.getSourceAlign().equals(sourceAlign))
				continue;
			if (connection.containsAsSource(sourceIndex))
				toReturn = connection;
		}
		return toReturn;
	}
}