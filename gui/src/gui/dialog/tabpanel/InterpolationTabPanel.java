package gui.dialog.tabpanel;

import gui.dialog.collector.Collector;

import java.awt.BorderLayout;
import java.awt.Component;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;
import java.util.ArrayList;
import java.util.List;

import javax.swing.BoxLayout;
import javax.swing.JButton;
import javax.swing.JComboBox;
import javax.swing.JLabel;
import javax.swing.JPanel;
import javax.swing.border.EmptyBorder;

import controller.GuiController;

public class InterpolationTabPanel extends TabPanel {
	
	private static final long serialVersionUID = -7108123285574614990L;
	
	private static final String TITLE_INTERPOLATION = "Interpolation";
	
	private static final String[] interpolations = { "none selected",
		"bilinear", "bicubic", "average", "nearest_neighbor",
		"n-nearest_neighbor", "conservative", "no_value", "fixed_value",
		"user_defined", "index_based" };
	
	private List<String> selectedInterpolations = new ArrayList<String>();
	
	public InterpolationTabPanel(Collector collector, 
			String transientStandardName, String grid1, String grid2) {
		super(collector, transientStandardName, grid1, grid2);
		createLayout();
	}
	
	@Override
	protected void collect() {
		GuiController.getInstance().setCouplingData(transientStandardName, 
				grid1, grid2, selectedInterpolations);
	}
	
	@Override
	protected void createLayout() {
		setLayout(new BorderLayout(5, 5));

		// top: headline
		JPanel top = createHeadlinePanel(TITLE_INTERPOLATION);

		// center
		JPanel center = createCenterPanel();

		// center: interpolation methods
		JPanel interpolationMethods = createInterpolationMethodOptionsPanel();
		center.add(interpolationMethods);

		// bottom
		JPanel bottom = createBottomPanel();

		add(top, BorderLayout.PAGE_START);
		add(center, BorderLayout.CENTER);
		add(bottom, BorderLayout.PAGE_END);
	}
	
	private JPanel createInterpolationMethodOptionsPanel() {
		// the panel and its layout
		JPanel interpolationMethods = new JPanel();
		interpolationMethods.setLayout(new BoxLayout(interpolationMethods,
				BoxLayout.PAGE_AXIS));

		// label
		JLabel chooseLabel = new JLabel(
				"Choose preferred interpolation method.");
		chooseLabel.setAlignmentX(Component.CENTER_ALIGNMENT);
		chooseLabel.setBorder(new EmptyBorder(5, 5, 0, 5));
		interpolationMethods.add(chooseLabel);

		// option 1
		JPanel option1 = new JPanel();
		JLabel option1Label = new JLabel("Option 1: ");
		option1.add(option1Label);
		final JComboBox<String> interpolationList1 = new JComboBox<String>(
				interpolations);
		interpolationList1.setSelectedIndex(0);
		interpolationList1.setBorder(new EmptyBorder(5, 5, 5, 5));
		option1.add(interpolationList1);
		interpolationList1.addActionListener(new ActionListener() {			
			@Override
			public void actionPerformed(ActionEvent arg0) {
				String interpolation = (String) interpolationList1
						.getSelectedItem();
				updateSelectedInterpolations(0, interpolation);
			}
		});

		// option 2
		JPanel option2 = new JPanel();
		JLabel option2Label = new JLabel("Option 2: ");
		option2.add(option2Label);
		final JComboBox<String> interpolationList2 = new JComboBox<String>(
				interpolations);
		interpolationList2.setSelectedIndex(0);
		interpolationList2.setBorder(new EmptyBorder(5, 5, 5, 5));
		option2.add(interpolationList2);
		interpolationList2.addActionListener(new ActionListener() {			
			@Override
			public void actionPerformed(ActionEvent arg0) {
				String interpolation = (String) interpolationList2
						.getSelectedItem();
				updateSelectedInterpolations(1, interpolation);
			}
		});

		// option 3
		JPanel option3 = new JPanel();
		JLabel option3Label = new JLabel("Option 3: ");
		option3.add(option3Label);
		final JComboBox<String> interpolationList3 = new JComboBox<String>(
				interpolations);
		interpolationList3.setSelectedIndex(0);
		interpolationList3.setBorder(new EmptyBorder(5, 5, 5, 5));
		option3.add(interpolationList3);
		interpolationList3.addActionListener(new ActionListener() {			
			@Override
			public void actionPerformed(ActionEvent arg0) {
				String interpolation = (String) interpolationList3
						.getSelectedItem();
				updateSelectedInterpolations(2, interpolation);
			}
		});

		// button for adding more options
		JButton newButton = new JButton("Add more interpolations");
		newButton.setAlignmentX(Component.CENTER_ALIGNMENT);
		// TODO add more JComboBoxes

		// add elements to panel
		interpolationMethods.add(option1);
		interpolationMethods.add(option2);
		interpolationMethods.add(option3);
		interpolationMethods.add(newButton);
		return interpolationMethods;
	}
	
	private void updateSelectedInterpolations(int index, String value) {
		selectedInterpolations.set(index, value);
	}

}
