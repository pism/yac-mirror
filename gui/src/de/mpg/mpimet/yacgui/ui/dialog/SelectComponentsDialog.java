package de.mpg.mpimet.yacgui.ui.dialog;

import java.awt.Dimension;
import java.awt.GridBagConstraints;
import java.awt.GridBagLayout;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;
import java.util.ArrayList;
import java.util.List;
import java.util.Map;

import javax.swing.BorderFactory;
import javax.swing.JButton;
import javax.swing.JDialog;
import javax.swing.JList;
import javax.swing.JPanel;
import javax.swing.JScrollPane;
import javax.swing.JTable;
import javax.swing.ListSelectionModel;
import javax.swing.border.EmptyBorder;
import javax.swing.table.AbstractTableModel;

import de.mpg.mpimet.yacgui.xml.Component;
import de.mpg.mpimet.yacgui.xml.Couple;

public class SelectComponentsDialog extends JDialog {

	private static final long serialVersionUID = 1311022694660512420L;

	private static final String TITLE = "Components";
	private static final String TITLE_LEFT_COMPONENT = "Left Component";
	private static final String TITLE_RIGHT_COMPONENT = "Right Component";
	private static final String TITLE_COUPLING_TABLE = "Existing couplings";
	
	private static final String LABEL_APPLY = "Apply";
	private static final String LABEL_CLOSE = "Close";
	
	private static final int DIALOG_WIDTH = 420;
	private static final int DIALOG_HEIGHT = 300;
	
	//TODO revise parameters for dialog
	public SelectComponentsDialog(Map<Integer, Component> map, Map<String, Couple> map2) {
		super();
		
		setTitle(TITLE);
		setPreferredSize(new Dimension(DIALOG_WIDTH, DIALOG_HEIGHT));
		
		setContentPane(createContentPane(map, map2));

		pack();
	}
	
	private JPanel createContentPane(Map<Integer, Component> map, Map<String, Couple> map2) {
		
		JPanel mainPanel = new JPanel();
		mainPanel.setLayout(new GridBagLayout());
		mainPanel.setBorder(new EmptyBorder(5, 5, 5, 5));
		
		String[] listData = new String[map.size()];
		
		int i = 0;
		for(Integer key : map.keySet()) {
			listData[i++] = map.get(key).getName();
		}
		
		JList<String> leftCompsList = new JList<String>(listData);
		leftCompsList.setLayoutOrientation(JList.VERTICAL);
		JScrollPane listScroller = new JScrollPane(leftCompsList);
		
		listScroller.setBorder(BorderFactory.createTitledBorder(TITLE_LEFT_COMPONENT));
		GridBagConstraints c = new GridBagConstraints();
		c.gridx = 0;
		c.gridy = 0;
		c.weightx = 0.5;
		c.weighty = 0.5;
		c.fill = GridBagConstraints.BOTH;
		mainPanel.add(listScroller, c);
		
		JList<String> rightCompsList = new JList<String>(listData);
		rightCompsList.setLayoutOrientation(JList.VERTICAL);
		listScroller = new JScrollPane(rightCompsList);
		listScroller.setBorder(BorderFactory.createTitledBorder(TITLE_RIGHT_COMPONENT));
		c = new GridBagConstraints();
		c.gridx = 1;
		c.gridy = 0;
		c.weightx = 0.5;
		c.weighty = 0.5;
		c.fill = GridBagConstraints.BOTH;
		mainPanel.add(listScroller, c);


		JTable table = new JTable(new CouplingTableModel(map2));
		table.setSelectionMode(ListSelectionModel.SINGLE_SELECTION);
		JScrollPane scrollPane = new JScrollPane(table);
		table.setFillsViewportHeight(true);
		scrollPane.setBorder(BorderFactory.createTitledBorder(TITLE_COUPLING_TABLE));
		
		c = new GridBagConstraints();
		c.gridx = 0;
		c.gridy = 1;
		c.gridheight = 1;
		c.gridwidth = 2;
		c.weighty = 0.5;
		c.fill = GridBagConstraints.BOTH;
		mainPanel.add(scrollPane, c);
		
		JPanel buttonsPanel = new JPanel();
		
		final JButton applyButton = new JButton(LABEL_APPLY);
		applyButton.addActionListener(new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent event) {
				//TODO set current selected components in main window
			}
		});
		buttonsPanel.add(applyButton);
		final JButton closeButton = new JButton(LABEL_CLOSE);
		closeButton.addActionListener(new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent e) {
				SelectComponentsDialog.this.dispose();
			}
		});
		buttonsPanel.add(closeButton);
		
		c = new GridBagConstraints();
		c.gridx = 0;
		c.gridy = 2;
		c.gridheight = 1;
		c.gridwidth = 2;
		
		mainPanel.add(buttonsPanel, c);
		
		return mainPanel;
	}
	
	public static class CouplingTableModel extends AbstractTableModel {
		
		private static final long serialVersionUID = -7790031145848659044L;
		
		private static final String[] columnNames = {"Coupling between", "Number of coupled fields"};

		private Map<String, Couple> map;// TODO revise parameters
		private List<Couple> list;
		
		public CouplingTableModel(Map<String, Couple> map2) {
			// TODO revise parameters
			
			map = map2;
			list = new ArrayList<Couple>(map.values());
		}

		@Override
		public Object getValueAt(int rowIndex, int columnIndex) {
			if (columnIndex == 0) {
				return list.get(rowIndex).getComponent1Id() + "<->" + list.get(rowIndex).getComponent2Id();
			} else if (columnIndex == 1) {
				return list.get(rowIndex).getTransientCouples().size();
			}
			return null;
		}
		
		@Override
		public int getRowCount() {
			return map.size();
		}
		
		@Override
		public int getColumnCount() {
			return columnNames.length;
		}
		
		@Override
		public String getColumnName(int column) {
			return columnNames[column];
		}
	}
}
