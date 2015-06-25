package de.mpg.mpimet.yacgui.ui.dialog;

import java.awt.BorderLayout;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;

import javax.swing.BorderFactory;
import javax.swing.BoxLayout;
import javax.swing.JButton;
import javax.swing.JDialog;
import javax.swing.JList;
import javax.swing.JPanel;
import javax.swing.JTable;
import javax.swing.ListSelectionModel;
import javax.swing.border.EmptyBorder;
import javax.swing.table.AbstractTableModel;
import javax.swing.table.TableModel;

public class SelectComponentsDialog extends JDialog {

	private static final long serialVersionUID = 1311022694660512420L;

	private static final String TITLE = "Components";
	private static final String TITLE_LEFT_COMPONENT = "Left Component";
	private static final String TITLE_RIGHT_COMPONENT = "Right Component";
	
	private static final String LABEL_APPLY = "Apply";
	private static final String LABEL_CLOSE = "Close";
	
	
	public SelectComponentsDialog() {
		super((JDialog) null, true);
		
		setTitle(TITLE);
		
		setContentPane(createContentPane());

		pack();
	}
	
	private JPanel createContentPane() {
		
		JPanel mainPanel = new JPanel();
		mainPanel.setLayout(new BorderLayout());
		mainPanel.setBorder(new EmptyBorder(5, 5, 5, 5));
		
		JPanel listsPanel = new JPanel();
		listsPanel.setLayout(new BoxLayout(listsPanel, BoxLayout.LINE_AXIS));
		
		String[] listData = new String[]{"comp1", "comp2"};
		
		JList<String> leftCompsList = new JList<String>(listData);
		leftCompsList.setLayoutOrientation(JList.VERTICAL);
		leftCompsList.setBorder(BorderFactory.createTitledBorder(TITLE_LEFT_COMPONENT));
		
		JList<String> rightCompsList = new JList<String>(listData);
		rightCompsList.setLayoutOrientation(JList.VERTICAL);
		rightCompsList.setBorder(BorderFactory.createTitledBorder(TITLE_RIGHT_COMPONENT));
		
		listsPanel.add(leftCompsList);
		listsPanel.add(rightCompsList);
		
		String[] columnNames = {"First Name",
                "Last Name",
                "Sport",
                "# of Years",
                "Vegetarian"};

		Object[][] data = {
		{"Kathy", "Smith",
		"Snowboarding", new Integer(5), new Boolean(false)},
		{"John", "Doe",
		"Rowing", new Integer(3), new Boolean(true)},
		{"Sue", "Black",
		"Knitting", new Integer(2), new Boolean(false)},
		{"Jane", "White",
		"Speed reading", new Integer(20), new Boolean(true)},
		{"Joe", "Brown",
		"Pool", new Integer(10), new Boolean(false)}
		};
		
		TableModel couplingTableModel = new AbstractTableModel() {
			private static final long serialVersionUID = -7790031145848659044L;

			@Override
			public Object getValueAt(int rowIndex, int columnIndex) {
				return data[rowIndex][columnIndex];
			}
			
			@Override
			public int getRowCount() {
				return data.length;
			}
			
			@Override
			public int getColumnCount() {
				return columnNames.length;
			}
		};
		

		JTable table = new JTable(couplingTableModel);
		table.setSelectionMode(ListSelectionModel.SINGLE_SELECTION);
		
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
		
		mainPanel.add(listsPanel, BorderLayout.PAGE_START);

		mainPanel.add(table, BorderLayout.CENTER);
		mainPanel.add(buttonsPanel, BorderLayout.PAGE_END);
		
		return mainPanel;
	}
}
